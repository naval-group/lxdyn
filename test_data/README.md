# test_data

Every input the tests read.

| Folder | What |
|---|---|
| `yaml/` | simulation inputs for the unit tests |
| `tutorials/` | the documented tutorials, which the integration tests and the gRPC scenarios also run |
| `hdb/`, `precal/` | hydrodynamic databases, from AQUA+ and from PRECAL_R |
| `stl/` | meshes |
| `json/` | JSON inputs |

A unit suite finds this folder through the absolute path compiled into it; `$XDYN_TEST_DATA_DIR` points a suite built elsewhere at a checkout's copy.
