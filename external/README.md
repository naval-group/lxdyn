# external

Third-party sources compiled into xdyn, each copied in whole with its license. Each tree's `PROVENANCE.md` names where it comes from and lists every edit made to it here, so an update is a fresh copy plus those edits.

| Tree | What |
|---|---|
| `fmi2/` | the FMI 2.0 headers the FMU implements |
| `rapidjson/` | JSON parsing |
| `stb/` | image reading, for a seabed given as a depth image |
| `thirdparty/base91x/` | base91 encoding |
| `thirdparty/eigen3-hdf5/` | Eigen matrices to and from HDF5 |
| `websocketpp/` | the websocket server and client |

The lint and clang-tidy leave these trees out, as someone else's code.
