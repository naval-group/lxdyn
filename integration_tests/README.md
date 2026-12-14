# integration_tests

xdyn tested as a user runs it, as a black box.

| Folder | What | Command |
|---|---|---|
| `cli/` | the command line on the tutorials and issue inputs | `mise run integration` |
| `json_cosim/` | the JSON cosimulation over a websocket | `mise run integration` |
| `deploy/` | the image: it starts, simulates, and serves gRPC | `mise run deploy:test` |

`mise run integration` builds xdyn first. Each script also runs alone, with `$XDYN` naming the xdyn under test: `uv run --script integration_tests/cli/test_cli.py`.
