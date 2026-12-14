"""A Python force model that asks xdyn for the linearized wave spectrum, so the wave information
makes a full round trip: the client, xdyn, model.py, xdyn, the client."""

import logging
import math
import sys

import pytest

from xdyn_grpc.cosimulation import CosimulationEuler

SERVICE_NAME = "xdyn-client"

logging.basicConfig(
    format="%(asctime)s,%(msecs)d ["
    + SERVICE_NAME
    + "] - %(levelname)-4s [%(filename)s:%(lineno)d] %(message)s",
    datefmt="%d-%m-%Y:%H:%M:%S",
)
LOGGER = logging.getLogger(__name__)
LOGGER.setLevel(logging.INFO)

XDYN_SERVER_URL = "localhost:9003"


@pytest.fixture(autouse=True)
def servers(serve, xdyn, examples):
    serve("force_model", sys.executable, examples / "wave+force/model.py", port=9002)
    # xdyn_grpc binds force models to 9002, so xdyn's cosimulation server takes 9003.
    serve("xdyn", *xdyn, "serve-cs", "xdyn.yml", "--dt", "0.1", "-g", "-p", "9003", port=9003)


def test_should_get_phases():
    cosim = CosimulationEuler(XDYN_SERVER_URL)

    dt = 2
    state = {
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
        "phi": 0,
        "theta": 0,
        "psi": 0,
    }
    requested_output = ["phase0(TestBody)"]
    results = cosim.step(state, dt, requested_output)
    assert "phase0(TestBody)" in results["extra_observations"]
    for phase0 in results["extra_observations"]["phase0(TestBody)"]:
        assert phase0 > 0
        assert phase0 < math.pi * 2

