"""Python force models that xdyn calls over gRPC. xdyn_grpc binds them to 9002, so xdyn's own
cosimulation server takes 9003."""

import logging
import sys

import pytest
from websocket import create_connection

SERVICE_NAME = "xdyn-client"

logging.basicConfig(
    format="%(asctime)s,%(msecs)d ["
    + SERVICE_NAME
    + "] - %(levelname)-4s [%(filename)s:%(lineno)d] %(message)s",
    datefmt="%d-%m-%Y:%H:%M:%S",
)
LOGGER = logging.getLogger(__name__)
LOGGER.setLevel(logging.INFO)

XDYN_SERVER_URL = "ws://localhost:9003"
HARMONIC_OSCILLATOR = (sys.executable, "-m", "xdyn_grpc.forces.harmonic_oscillator")


@pytest.fixture
def cosim_servers(serve, xdyn):
    serve("force_model", *HARMONIC_OSCILLATOR, port=9002)
    serve("xdyn", *xdyn, "serve-cs", "tutorial_10_gRPC_force_model.yml", "--dt", "0.1", "-p", "9003", port=9003)


def run(state):
    """Run a cosimulation step."""
    import json

    ws = create_connection(XDYN_SERVER_URL)
    ws.send(json.dumps(state))
    result = ws.recv()
    ws.close()
    return json.loads(result)


def test_a_simulation_writes_one_line_per_step(serve, run_xdyn, work):
    serve("force_model", *HARMONIC_OSCILLATOR, port=9002)
    run_xdyn(
        "tutorial_10_gRPC_force_model.yml",
        "tutorial_10_gRPC_force_model_commands.yml",
        *("--dt", "0.1", "--tend", "0.2", "-o", "out.csv"),
    )
    assert len((work / "out.csv").read_text().splitlines()) == 4  # the header and 3 steps


@pytest.mark.usefixtures("cosim_servers")
def test_should_get_the_right_number_of_results_from_xdyn_in_cosim_mode():
    state = {
        "Dt": 2,
        "states": [
            {
                "t": 0,
                "x": 0,
                "y": 8,
                "z": 12,
                "u": 1,
                "v": 0,
                "w": 0,
                "p": 0,
                "q": 1,
                "r": 0,
                "qr": 1,
                "qi": 0,
                "qj": 0,
                "qk": 0,
            }
        ],
        "commands": {"parametric oscillator(omega)": 3},
    }
    res = run(state)
    assert len(res["t"]) == 21
    assert len(res["x"]) == 21
    assert len(res["y"]) == 21
    assert len(res["z"]) == 21
    assert len(res["u"]) == 21
    assert len(res["v"]) == 21
    assert len(res["w"]) == 21
    assert len(res["p"]) == 21
    assert len(res["q"]) == 21
    assert len(res["r"]) == 21
    assert len(res["qr"]) == 21
    assert len(res["qi"]) == 21
    assert len(res["qj"]) == 21
    assert len(res["qk"]) == 21
    assert len(res["phi"]) == 21
    assert len(res["theta"]) == 21
    assert len(res["psi"]) == 21


@pytest.mark.usefixtures("cosim_servers")
def test_extra_observations():
    state = {
        "Dt": 2,
        "states": [
            {
                "t": 0,
                "x": 0,
                "y": 8,
                "z": 12,
                "u": 1,
                "v": 0,
                "w": 0,
                "p": 0,
                "q": 1,
                "r": 0,
                "qr": 1,
                "qi": 0,
                "qj": 0,
                "qk": 0,
            }
        ],
        "commands": {"parametric oscillator(omega)": 3},
        "requested_output": ["k(TestShip)"],
    }
    results = run(state)
    assert "k(TestShip)" in results["extra_observations"]
    for result in results["extra_observations"]["k(TestShip)"]:
        assert result == 2


@pytest.mark.usefixtures("cosim_servers")
def test_extra_observations_are_in_sync_with_time():
    state = {
        "Dt": 2,
        "states": [
            {
                "t": 0,
                "x": 0,
                "y": 8,
                "z": 12,
                "u": 1,
                "v": 0,
                "w": 0,
                "p": 0,
                "q": 1,
                "r": 0,
                "qr": 1,
                "qi": 0,
                "qj": 0,
                "qk": 0,
            }
        ],
        "commands": {"parametric oscillator(omega)": 3},
        "requested_output": ["harmonic_oscillator_time(TestShip)"],
    }
    results = run(state)
    assert "harmonic_oscillator_time(TestShip)" in results["extra_observations"]
    for i, harmonic_oscillator_time in enumerate(
        results["extra_observations"]["harmonic_oscillator_time(TestShip)"]
    ):
        t = results["t"][i]
        assert abs(harmonic_oscillator_time - t) <= t * 1e-6


@pytest.mark.parametrize(
    ("yml", "script"),
    [("tutorial_13_hdb_force_model.yml", "check_hdb.py"), ("tutorial_13_precal_r_force_model.yml", "check_precal_r.py")],
    ids=["hdb", "precal-r"],
)
def test_every_coefficient_reaches_the_force_model_unaltered(serve, run_xdyn, check, examples, yml, script):
    serve("force_model", sys.executable, examples / "force/hdb_force_model.py", port=9002)
    run_xdyn(yml, "--dt", "1", "--tend", "0", "-o", "out.csv")
    check(script)


def test_filtered_states_with_a_zero_time_constant_equal_the_raw_ones(serve, run_xdyn, check, examples):
    serve("force_model", sys.executable, examples / "force/filtered_force.py", port=9002)
    run_xdyn("tutorial_14_filtered_states.yml", "--dt", "0.1", "--tend", "40")
    check("check_filtered_states.py")
