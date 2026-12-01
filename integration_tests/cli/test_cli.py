# /// script
# requires-python = "==3.14.*"
# dependencies = ["h5py", "numpy", "pytest"]
#
# [tool.uv]
# python-preference = "only-managed"
# ///
"""xdyn run as a user runs it, each test in a fresh copy of the tutorials and this folder's inputs.

    uv run --script integration_tests/cli/test_cli.py [-k issue_39]

$XDYN is the command under test, `mise run zig:build`'s xdyn by default. It may carry a
runner: XDYN="qemu-aarch64 path/to/xdyn".
"""

import csv
import os
import re
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

import h5py
import numpy as np
import pytest

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]
INPUTS = [
    "issue_196_test.yml",
    "issue_196_test.raodb.ini",
    "issue_202.yml",
    "issue_39.yml",
    "issue_39.csv",
    "issue_235.yml",
]


def default_xdyn() -> str:
    build = subprocess.run(["sh", REPO / "tools/build-dir.sh"], capture_output=True, text=True, check=True)
    return f"{build.stdout}/bin/xdyn"


XDYN = shlex.split(os.environ.get("XDYN") or default_xdyn())


@pytest.fixture
def work(tmp_path: Path) -> Path:
    shutil.copytree(REPO / "test_data/tutorials", tmp_path, dirs_exist_ok=True)
    for name in INPUTS:
        shutil.copy(HERE / name, tmp_path)
    return tmp_path


def xdyn(work: Path, *args: str) -> subprocess.CompletedProcess[str]:
    # A server that wrongly starts would otherwise hang the suite.
    return subprocess.run([*XDYN, *args], cwd=work, capture_output=True, text=True, timeout=120)


def succeeds(work: Path, *args: str) -> subprocess.CompletedProcess[str]:
    result = xdyn(work, *args)
    assert result.returncode == 0, f"xdyn {shlex.join(args)} exited {result.returncode}:\n{result.stderr}"
    return result


def fails(work: Path, *args: str) -> subprocess.CompletedProcess[str]:
    result = xdyn(work, *args)
    assert result.returncode == 1, f"xdyn {shlex.join(args)} exited {result.returncode}, not 1:\n{result.stderr}"
    return result


def derive(work: Path, source: str, target: str, pattern: str, replacement: str) -> None:
    text = (work / source).read_text()
    (work / target).write_text(re.sub(pattern, replacement, text))


def rows(path: Path) -> list[dict[str, str]]:
    with path.open(newline="") as f:
        return list(csv.DictReader(f))


# Input errors


@pytest.mark.parametrize(
    "command",
    [
        ["--dt", "1", "--tend", "1", "tutorial_01_falling_ball.yml"],
        ["serve-cs", "--dt", "1", "-p", "9002", "tutorial_01_falling_ball.yml"],
        ["serve-me", "-p", "9002", "tutorial_01_falling_ball.yml"],
        ["gz", "--dphi=1", "--phi_max=1", "-s", "cube.stl", "tutorial_01_falling_ball.yml"],
    ],
    ids=["run", "serve-cs", "serve-me", "gz"],
)
def test_an_invalid_yaml_fails_every_command(work: Path, command: list[str]):
    derive(work, "tutorial_01_falling_ball.yml", "tutorial_01_falling_ball.yml", "rotations", "rrrotations")
    fails(work, *command)


@pytest.mark.parametrize(
    "times",
    [["--dt", "0.1"], ["--dt", "0.1", "--tstart", "1", "--tend", "0"]],
    ids=["missing", "inverted"],
)
def test_the_time_range_is_an_input_error(work: Path, times: list[str]):
    result = fails(work, "tutorial_01_falling_ball.yml", *times)
    assert re.search("invalid.*--tend", result.stderr), result.stderr


# Outputs

EXTRA_DATASETS = [
    "/inputs/meshes/TestShip/faces",
    "/inputs/yaml/input",
    "/outputs/waves/t",
    "/outputs/waves/x",
    "/outputs/waves/y",
    "/outputs/waves/z",
    "/outputs/spectra/00/a",
    "/outputs/spectra/00/gamma",
    "/outputs/spectra/00/k",
    "/outputs/spectra/00/omega",
    "/outputs/spectra/00/phase",
]


def extra_datasets_in(path: Path) -> list[str]:
    with h5py.File(path, "r") as h5:
        return [name for name in EXTRA_DATASETS if isinstance(h5.get(name), h5py.Dataset)]


def test_the_hdf5_file_holds_the_extra_outputs_the_yaml_asks_for(work: Path):
    succeeds(work, "--dt", "1", "--tend", "1", "test_ship_in_waves.yml")
    assert extra_datasets_in(work / "test.h5") == EXTRA_DATASETS


def test_the_hdf5_file_holds_no_extra_output_unless_asked(work: Path):
    derive(work, "test_ship_in_waves.yml", "test_ship_in_waves.yml.new", "data:.*", "data: []")
    succeeds(work, "--dt", "1", "--tend", "1", "test_ship_in_waves.yml.new")
    assert extra_datasets_in(work / "test.h5") == []


def time_vector(path: Path) -> np.ndarray:
    if path.suffix == ".hdf5":
        with h5py.File(path, "r") as h5:
            return h5["outputs/t"][()]
    return np.genfromtxt(path, names=True, delimiter=",")["t"]


@pytest.mark.parametrize("solver", [[], ["-s", "euler"]], ids=["rk4", "euler"])
@pytest.mark.parametrize("output", ["res.hdf5", "res.csv"])
def test_the_time_vector_holds_every_step(work: Path, output: str, solver: list[str]):
    succeeds(work, "--dt", "0.1", "--tend", "1", "test_ship_in_waves.yml", "-o", output, *solver)
    t = time_vector(work / output)
    expected = np.arange(0, 1.1, 0.1)
    assert len(t) == len(expected) and np.allclose(t, expected), f"t = {t}"


# Tutorials


def test_the_propulsion_tutorial_runs_without_a_warning(work: Path):
    # The only CLI run of a propeller with commands; xdyn is otherwise silent on it.
    result = succeeds(work, "tutorial_06_propulsion.yml", "--dt", "0.1", "--tend", "1")
    output = result.stdout + result.stderr
    assert "Warning" not in output, output


def test_the_precal_r_tutorial_runs(work: Path):
    succeeds(work, "--dt", "1", "--tend", "1", "-o", "tsv", "tutorial_12_precal_r.yml")


# Issue regressions


def test_issue_39_commands_follow_the_csv_with_and_without_the_time_shift(work: Path):
    # issue_39.csv switches the command at 0.2, 0.26 and 10.01 s; shifted, its times start at 0.
    def command_at(t: float, switches: list[float]) -> float:
        for switch, value in zip(switches, [0, 23, 42]):
            if t < switch:
                return value
        return 65

    derive(work, "issue_39.yml", "issue_39_without_shift.yml", "match tstart: true", "match tstart: false")
    for yml, switches in [("issue_39.yml", [0, 0.06, 9.81]), ("issue_39_without_shift.yml", [0.2, 0.26, 10.01])]:
        succeeds(work, yml, "-s", "euler", "--dt", "1", "--tend", "11")
        output = rows(work / "issue_39.out.csv")
        assert len(output) > 1
        for row in output[1:]:
            expected = command_at(float(row["t"]), switches)
            got = (float(row["Xco"]), float(row["Fx(F1 TestShip TestShip)"]))
            assert got == (expected, expected), f"{yml}, t = {row['t']}: Xco and Fx are {got}, not {expected}"


def test_issue_196_reads_a_precal_r_file_with_windows_line_endings(work: Path):
    succeeds(work, "issue_196_test.yml", "--dt", "1", "--tend", "1")


def test_issue_199_reads_a_binary_stl(work: Path):
    binary_stl = (REPO / "test_data/stl/cube_binary.stl").as_posix()
    derive(work, "stable_cube_test.yml", "stable_cube_test_b.yml", "mesh: cube.stl", f"mesh: {binary_stl}")
    succeeds(work, "--dt", "1", "--tend", "1", "stable_cube_test_b.yml")


def test_issue_202_outputs_forces_in_the_body_frame(work: Path):
    # The resistance acts at the body origin, 1 m from the centre of inertia: a non-zero My
    # means the forces came out at the centre of inertia.
    exact = {
        "Fx(resistance curve TestShip TestShip)": -1,
        "Fy(resistance curve TestShip TestShip)": 0,
        "Fz(resistance curve TestShip TestShip)": 0,
        "Mx(resistance curve TestShip TestShip)": 0,
        "My(resistance curve TestShip TestShip)": 0,
        "Mz(resistance curve TestShip TestShip)": 0,
        "Fx(sum of forces TestShip TestShip)": -1,
        "Fy(sum of forces TestShip TestShip)": 0,
        "Mx(sum of forces TestShip TestShip)": 0,
        "Mz(sum of forces TestShip TestShip)": 0,
    }
    succeeds(work, "issue_202.yml", "--dt", "1", "--tend", "2")
    output = rows(work / "issue_202.csv")[1:]
    assert output
    for row in output:
        for column, expected in exact.items():
            assert float(row[column]) == expected, f"t = {row['t']}: {column} is {row[column]}, not {expected}"
        my = float(row["My(sum of forces TestShip TestShip)"])
        assert abs(my) < 2e-9, f"t = {row['t']}: My(sum of forces) is {my}"


def test_issue_235_duplicate_controller_names_are_an_input_error(work: Path):
    derive(work, "issue_235.yml", "issue_235.dup.yml", "Fin_Stabilizer_PS_co", "Fin_Stabilizer_SB_co")
    fails(work, "--dt", "1", "--tend", "1", "issue_235.dup.yml")


def test_issue_235_controller_outputs_go_to_hdf5(work: Path):
    succeeds(work, "issue_235.yml", "-s", "euler", "--dt", "1", "--tend", "1", "-o", "test.h5")


if __name__ == "__main__":
    basetemp = REPO / "build/scratch/integration-tests/cli"
    basetemp.parent.mkdir(parents=True, exist_ok=True)
    sys.exit(pytest.main([__file__, "-p", "no:cacheprovider", f"--basetemp={basetemp}", *sys.argv[1:]]))
