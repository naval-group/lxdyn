# Provenance

`eigen3-hdf5.hpp` and `eigen3-hdf5-sparse.hpp` are vendored from
[`garrison/eigen3-hdf5`](https://github.com/garrison/eigen3-hdf5) at
`f1619745c0adda2450fb5e051e0733f449ef3217` (2021-08-26), upstream's tip: the project has not moved
since. MIT, © 2013 James R. Garrison, in `LICENSE` from the same commit.

Only `eigen3-hdf5.hpp` is included by xdyn (`xdyn/mesh/stl_io_hdf5.cpp`, `xdyn/observers/Hdf5WaveObserver.cpp`);
`eigen3-hdf5-sparse.hpp` comes along because upstream ships the pair. Vendored rather than a git
submodule, because a submodule is outside a Nix flake's source tree and could not be pinned by hash.

## Local edits

None: both headers and `LICENSE` are byte-identical to upstream's. Upstream's `README.rst`,
`sparseh5.py` and `unittests/` are left out. An update is a copy of both headers from a newer
commit, plus the edits listed here.
