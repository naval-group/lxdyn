"""Fixtures that run xdyn and its Python peers on localhost for the scenarios in this folder.

$XDYN is the command under test, `mise run zig:build`'s xdyn by default. It may carry a
runner: XDYN="qemu-aarch64 path/to/xdyn".
"""

import os
import shlex
import shutil
import socket
import subprocess
import sys
import time
from collections.abc import Callable, Generator, Iterator
from pathlib import Path

import pytest

REPO = Path(__file__).resolve().parents[3]
LOG_TAIL = 40


def default_xdyn() -> list[str]:
    build = subprocess.run(["sh", REPO / "tools/build-dir.sh"], capture_output=True, text=True, check=True)
    xdyn = Path(build.stdout) / "bin/xdyn"
    if not xdyn.exists():
        pytest.fail(f"{xdyn} is missing: run `mise run zig:build` first", pytrace=False)
    return [str(xdyn)]


@pytest.fixture(scope="session")
def xdyn() -> list[str]:
    return shlex.split(os.environ["XDYN"]) if "XDYN" in os.environ else default_xdyn()


@pytest.fixture(scope="session")
def examples() -> Path:
    return REPO / "xdyn_grpc/examples"


# Some tutorials name their gRPC peers as docker-compose services did.
COMPOSE_PEERS = {
    "waves-server:50051": "localhost:50051",
    "force-model:9002": "localhost:9002",
    "python-controller:9002": "localhost:9002",
    "pid:9002": "localhost:9002",
}


def localize(path: Path) -> None:
    text = path.read_text()
    for peer, local in COMPOSE_PEERS.items():
        text = text.replace(peer, local)
    path.write_text(text)


@pytest.fixture
def work(tmp_path: Path, request: pytest.FixtureRequest) -> Path:
    shutil.copytree(REPO / "test_data/tutorials", tmp_path, dirs_exist_ok=True)
    for yml in request.path.parent.glob("*.yml"):
        shutil.copy(yml, tmp_path)
    for yml in tmp_path.glob("*.yml"):
        localize(yml)
    return tmp_path


def accepts(port: int) -> bool:
    with socket.socket() as s:
        s.settimeout(1)
        return s.connect_ex(("127.0.0.1", port)) == 0


def tail(log: Path) -> str:
    return "\n".join(log.read_text(errors="replace").splitlines()[-LOG_TAIL:])


@pytest.fixture
def serve(work: Path) -> Iterator[Callable[..., None]]:
    servers: list[subprocess.Popen[bytes]] = []

    def start(label: str, *command: str | Path, port: int, timeout: float = 20) -> None:
        # xdyn binds with SO_REUSEPORT, so a leftover server would answer in place of this one.
        if accepts(port):
            pytest.fail(f"port {port} is already in use, by a server an earlier run left?", pytrace=False)
        log = work / f"{label}.log"
        # Unbuffered, so the log of a killed Python model is complete.
        env = {**os.environ, "PYTHONUNBUFFERED": "1"}
        with log.open("wb") as out:
            server = subprocess.Popen(command, cwd=work, stdout=out, stderr=subprocess.STDOUT, env=env)
        servers.append(server)
        deadline = time.monotonic() + timeout
        while not accepts(port):
            if server.poll() is not None:
                pytest.fail(f"{label} exited {server.returncode} before listening on {port}:\n{tail(log)}")
            if time.monotonic() > deadline:
                pytest.fail(f"{label} is not listening on {port} after {timeout} s:\n{tail(log)}")
            time.sleep(0.05)

    yield start
    # xdyn ignores SIGTERM; the wait keeps the port free for the next test's server.
    for server in servers:
        server.kill()
        server.wait()


@pytest.fixture
def run_xdyn(xdyn: list[str], work: Path) -> Callable[..., None]:
    def run(*args: str) -> None:
        # xdyn waits on its gRPC peers, so a stuck model would otherwise hang the suite.
        result = subprocess.run([*xdyn, *args], cwd=work, capture_output=True, text=True, timeout=300)
        assert result.returncode == 0, f"xdyn {shlex.join(args)} exited {result.returncode}:\n{result.stderr}"

    return run


@pytest.fixture
def check(work: Path, request: pytest.FixtureRequest) -> Callable[[str], None]:
    # The check scripts assert on xdyn's outputs in the current directory as they load.
    def run(script: str) -> None:
        result = subprocess.run(
            [sys.executable, request.path.parent / script], cwd=work, capture_output=True, text=True
        )
        assert result.returncode == 0, f"{script} failed:\n{result.stdout}{result.stderr}"

    return run


@pytest.hookimpl(wrapper=True)
def pytest_runtest_makereport(
    item: pytest.Item, call: pytest.CallInfo[None]
) -> Generator[None, pytest.TestReport, pytest.TestReport]:
    report = yield
    work = getattr(item, "funcargs", {}).get("work")
    if report.failed and work is not None:
        for log in sorted(work.glob("*.log")):
            report.sections.append((f"{log.name}, last {LOG_TAIL} lines", tail(log)))
    return report
