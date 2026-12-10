# xdyn

One folder per module, each named after what it holds. A module's tests are in its `unit_tests/`, and a test that builds a `Sim` is in `simulator_api/unit_tests/`. `mise run lint` holds each module to the includes the table in `tools/lint.sh` allows.

| Module | What it holds |
|---|---|
| `core/` | the engine: `Sim`, `Body`, `SimulatorBuilder`, `EnvironmentAndFrames`, `History`. It names the model interfaces only, and works on parsed input |
| `simulator_api/` | YAML and meshes to a `Sim` and its controllers: the one module that depends on every model, and `model_tables.cpp`, which adds the gRPC models to the folder tables |
| `force_models/` | `ForceModel` and its surface bases, one class per force model, and `force_model_table.cpp`, the force models a YAML file can name but `grpc` |
| `wind_models/` | `WindModel`, its implementations, and `wind_model_table.cpp` |
| `current_models/` | `UWCurrentModel`, its implementations, `Seabed`, and `current_model_table.cpp` |
| `wave_models/` | the free surfaces (`waves`, `no waves`), wave models, spectra, spreadings, discretization, and `wave_model_table.cpp` |
| `observers/` | the CSV, TSV, JSON, map, HDF5 and websocket outputs, and `ListOfObservers` |
| `servers/` | `xdyn serve-cs`, `serve-me` and `serve-waves`: the servers and their gRPC and websocket services |
| `cli/` | the command line, in Zig: the option tables, the parser, the help and the diagnostics on stderr |
| `c_api/` | the C interface each command runs through |
| `input/` | the parsed input types, `YamlSimulatorInput` and its parts |
| `yaml_parser/` | YAML to `input/`; the one module whose headers name yaml-cpp |
| `hydro_db/` | HDB and Precal files: grammar, parsers, radiation damping, RAO interpolation |
| `mesh/` | meshes, `GeometricTypes3d`, and the STL reader and writers |
| `controllers/` | the PID and CSV controllers and their table, and the listeners for `commands:` and `setpoints:` |
| `grpc/` | the client side of gRPC force, wave and controller models, and the protobuf conversions |
| `gz_curves/` | GZ stability curves |
| `hdf5/` | `H5_Tools` and `h5_interface`: reading and writing HDF5 through its C++ API |
| `exceptions/` | the exception types |
