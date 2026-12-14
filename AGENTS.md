# AGENTS.md

## Rules

- No AI-generated prose in issues or pull requests. A human explains the problem and the fix; generated code is fine if a human can defend it.
- Never add `pkgs.boost`, `pkgs.grpc`, `pkgs.hdf5` or `pkgs.binutils` to the devShell. They are libstdc++ builds, and mixing them with libc++ causes link failures far from the cause. The C++ libraries come only from the closures and the trees the flake pins, which reach `zig build` by path.
- `ssc/`, `proto/` and `xdyn_grpc/` are lxdyn's own code: fix defects there directly. `external/` is vendored third-party code: list any edit in that tree's `PROVENANCE.md`.
- Comments explain why, never what. No dates or changelog notes in comments.

## Before calling a change done

```sh
zig build test                 # unit tests, the Zig command line's, then SSC's run_ssc_tests
mise run format                # clang-format the C and C++, zig fmt the Zig; lint fails without it
mise run lint                  # tabs and clang-format in the C and C++, zig fmt on the Zig
mise run python:lint           # if you touched Python
mise run wrapper:test          # if you touched xdyn_wrapper_python/
mise run fmu:test              # if you touched xdyn_wrapper_fmi/
mise run integration           # if you touched the CLI or the YAML parser
mise run grpc:test             # if you touched proto/ or xdyn_grpc/
nix flake check                # the native checks, hermetic
nix build .#cross-checks       # the other targets, if you touched the build or something platform-specific
```

Run one test with `zig build test -- --gtest_filter='Gravity*'`, or skip the long end-to-end ones with `--gtest_filter=-'*LONG*'`. Run one CLI scenario with `uv run --script integration_tests/cli/test_cli.py -k issue_39`. The suites write their fixtures and outputs into the directory they run from, so never start `run_all_tests` from the repository root.

## Layout

| Path | What |
|---|---|
| `xdyn/` | one folder per module; [`xdyn/README.md`](xdyn/README.md) says what each holds, and the table in `tools/lint.sh` what each may include |
| `xdyn/force_models/` | one class per force model, with a static `model_name()` that is its YAML key |
| `xdyn/force_models/force_model_table.cpp` | every force model a YAML file can name but `grpc`; a new force model is one line here |
| `xdyn/{wind,current,wave}_models/*_model_table.cpp` | every wind, current and wave model a YAML file can name but `grpc`, and the wave spectra and spreadings; a new one is one line in its folder's table |
| `xdyn/simulator_api/` | YAML and meshes to a `Sim` and its controllers, the one module that depends on every model; `model_tables.cpp` asks the folder tables, then the gRPC models, which only it registers |
| `xdyn/core/` | the engine; it includes the model interfaces only, and no parser or file reader |
| `xdyn/<module>/unit_tests/` | the GoogleTest suite of the module whose code it exercises; a test that builds a `Sim` goes in `simulator_api/unit_tests/` |
| `xdyn/main.zig`, `xdyn/cli/` | the `xdyn` binary: the command line in Zig, each command run through `xdyn/c_api/` |
| `ssc/` | SSC: units, interpolation, kinematics, solvers, websocket |
| `proto/`, `xdyn_grpc/` | the gRPC API, and the Python package for writing models against it, with its `examples/` and the scenarios that run them against xdyn |
| `xdyn_wrapper_python/`, `xdyn_wrapper_fmi/` | the pybind11 module and the FMU |
| `integration_tests/` | xdyn as a black box: the CLI's pytest script, the JSON cosimulation and the deploy image |
| `tools/deps/` | closure build scripts and `assets.sha256` |

`build.zig` globs its sources, so a new `.cpp` under `xdyn/<module>/` or `xdyn/<module>/unit_tests/` needs no registration. Each component has its own `build.zig` next to its sources. Each Python folder, `xdyn_wrapper_python/`, `xdyn_wrapper_fmi/` and `xdyn_grpc/`, is a uv project of its own with a `dev` group; a standalone script declares its dependencies in a PEP 723 header and runs with `uv run --script`. `zig build gen` writes the gRPC stubs and SSC's umbrella headers into the zig cache, so never commit generated files.

## Traps

- **`zig build` installs into `zig-out/`, which nothing reads.** Use `mise run zig:build` (`--prefix build/<triple>`).
- **`zig build test` installs nothing.** The integration lanes depend on `zig:build` for that reason: without it every CLI and scenario test fails on a missing xdyn.
- **Debug builds use `-Ddebug` (`mise run zig:debug`), never `-Doptimize=Debug`.** `mise run gdb` and `.gdbinit` expect the former.
- **Never check a cross target with `zig build test -Dtarget=...`.** On a host with `binfmt_misc` handlers it passes without qemu or wine. Use `mise run cross` in `nix develop .#cross`.
- **Every lane runs uv with `UV_LOCKED=1`, so a stale lock fails it.** After editing a `pyproject.toml`, run `UV_LOCKED=0 uv lock --project <folder>`: `uv lock` refuses to rewrite the lock wherever mise's environment sets the variable.
- **The deploy image is `FROM scratch` with static musl binaries.** It has no shell, so `--entrypoint sh` fails, and no CA certificates.
- **A release bumps `build.zig.zon` to the tag first** (`26.11` is `26.11.0` there), because Nix cannot see tags. The release workflows refuse a mismatch.

## The dependency closure

C++ dependencies are prebuilt per target triple and published as release assets that `tools/deps/assets.sha256` names. The devShell sets `$XDYN_CLOSURES` to a folder holding one closure per triple and `host-tools/` (protoc, grpc_cpp_plugin), and the pinned trees in `$XDYN_EIGEN`, `$XDYN_BOOST`, `$XDYN_YAML_CPP` and `$XDYN_GOOGLETEST`; the flake's derivations set the same variables. `zig build` never builds a closure: `.#built` and `.#built-cross` do, from the recipes in `tools/deps/`.

```sh
nix develop               # the native closure, published
nix develop .#cross       # + the three cross closures, qemu and wine
nix develop .#built       # the native closure built from this commit's recipes, ~20 min once
nix develop .#built-cross # every closure built, hours once
nix develop .#deps        # cmake, ninja and nasm, no closure: debug a recipe on the host
```

Triples: `x86_64-linux-gnu`, `x86_64-linux-musl`, `aarch64-linux-musl`, `x86_64-windows-gnu`. `mise tasks` lists everything else.
