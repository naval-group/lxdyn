These are integration tests for xdyn's gRPC interfaces: they show how users can define
their own wave, force and controller models and have xdyn call them over gRPC.

Each scenario starts at least two processes — one running xdyn, one running the
user-implemented model — and a test client that checks what came back. Run them with:

    mise run grpc:test                                      # lxdyn-grpc's unit tests and every scenario
    cd xdyn_grpc && uv run pytest tests/scenarios/waves     # one, once `mise run zig:build` has built xdyn

| Scenario           | What it exercises                                              |
|--------------------|----------------------------------------------------------------|
| `waves`            | a Python wave model called by xdyn (tutorial 9)                 |
| `waves_server`     | xdyn's own C++ Airy server, called by the Python client         |
| `force`            | Python force models: simulation, cosimulation, HDB, PRECAL-R, filtered states (tutorials 10, 13, 14) |
| `wave+force`       | a force model that requests wave data, so it round-trips through xdyn |
| `cosim`            | xdyn as a gRPC cosimulation server                              |
| `model_exchange`   | xdyn as a gRPC model-exchange server                            |
| `controller`       | a Python PID controller steering a ship (tutorial 11)           |

## How a scenario runs

Each test starts xdyn and its Python peers on localhost, waits for their ports and runs a
client against them, in a fresh copy of the inputs; `conftest.py` holds the fixtures. The
models it serves are in `xdyn_grpc/examples/`, or in `xdyn_grpc` itself. When a test fails,
its report ends with the last lines of each server's log.

- **Ports are hardcoded in `xdyn_grpc`** (50051 for waves, 9002 for forces and
  controllers). Where a Python model and xdyn's own server both wanted 9002, it is xdyn
  that moves to 9003 — see `wave+force/` and `force/`.
- **The demo inputs come from `test_data/tutorials/`**: every tutorial YAML, mesh, HDB
  and PRECAL-R file the scenarios need. Some YAMLs name their peers by hostname, so the
  harness rewrites those to localhost.

The deploy image, reached over a published port, is tested by `integration_tests/deploy/`.
