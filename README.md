# lxdyn

lxdyn is the LOTUSim fork of xdyn, a lightweight time-domain ship simulator.
It solves Newton's second law for a solid body under hydrodynamic forces, with its actuators and some non-linear effects.

The simulation is set up through a YAML file; the [user documentation](https://sirehna_naval_group.gitlab.io/sirehna/xdyn/) describes it, in French.

lxdyn comes as a binary, a Python wrapper, a gRPC Python package and an FMU.
The project is called lxdyn; the binary and the Python modules keep the name xdyn.

| Name | Description | Install |
|---|---|---|
| Binary | runs a YAML simulation, or serves co-simulation over gRPC or websocket | Linux x86_64 and aarch64, Windows x86_64: the [latest release](https://github.com/naval-group/lxdyn/releases/latest), or the image `ghcr.io/naval-group/lxdyn` |
| Python wrapper | the simulator as a Python module, `import xdyn` | Linux x86_64, CPython 3.11 to 3.15: `pip install lxdyn` |
| gRPC Python package | write force models, wave models and controllers in Python, `import xdyn_grpc` | `pip install lxdyn-grpc` |
| FMU | the simulator as an FMI 2.0 FMU | Linux and Windows: the zip on each [release](https://github.com/naval-group/lxdyn/releases) |

## Run a simulation

Download the `xdyn` binary for your platform from the [latest release](https://github.com/naval-group/lxdyn/releases/latest), extract it and put it on your `PATH`.
In a clone of this repository, run from [`test_data/tutorials/`](test_data/tutorials/):

```bash
xdyn run tutorial_01_falling_ball.yml --dt 0.1 --tend 1 -o tsv
```

`xdyn --help` lists the other commands.
The container image runs the same binary:

```bash
podman run --rm --userns=keep-id -v "$PWD:/data" ghcr.io/naval-group/lxdyn run tutorial_01_falling_ball.yml --dt 0.1 --tend 1 -o tsv
```

## Build

You need [Nix](https://nixos.org/download/) with flakes enabled: it provides zig, the tools and the prebuilt C++ dependencies.

```bash
nix develop
zig build test
```

[`CONTRIBUTING.md`](.github/CONTRIBUTING.md) has the rest: what changes from xdyn, the repository layout, the other tests, cross-compiling and the container.

## Contributing and license

[`CONTRIBUTING.md`](.github/CONTRIBUTING.md) explains how to propose a change.
See also [`GOVERNANCE.md`](GOVERNANCE.md), the [code of conduct](.github/CODE_OF_CONDUCT.md) and the [contributors](https://github.com/naval-group/lxdyn/graphs/contributors).

lxdyn follows [CalVer](https://calver.org/), `YY.MM.MICRO`. See the [tags](https://github.com/naval-group/lxdyn/tags).

xdyn was created in 2014 by IRT Jules Verne, SIREHNA, Naval Group and others, and continues as lxdyn at Naval Group. [`NOTICE.md`](NOTICE.md) has the notices and the contributors. Eclipse Public License 2.0, see [`LICENSE.md`](LICENSE.md).
