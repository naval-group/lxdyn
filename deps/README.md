# deps

The recipes that build xdyn's C++ dependency closures: gRPC (with abseil, protobuf, re2, c-ares and BoringSSL) and HDF5, against zig's libc++, one closure per target. `build.zig` compiles everything else from the trees the flake pins.

A build fetches the published closures, which `assets.sha256` names by release tag and hash, so these recipes run only to make a new set:

```sh
nix build .#libcxx-deps-x86_64-linux-gnu   # one target, in the sandbox
nix develop .#built                         # a shell whose closures are built from this commit's recipes
mise run deps:pack x86_64-linux-gnu         # pack a built closure as a release asset
```

`nix develop .#deps` runs the recipes on the host, one step at a time: `sh deps/build-all.sh x86_64-linux-gnu`.

| File | Does |
|---|---|
| `closures.nix` | the Nix side: the fetched closures, and the derivations that run these recipes |
| `copy-sources.sh` | copies the HDF5 and gRPC trees the flake pins into a writable source folder |
| `build-host-tools.sh` | a static `protoc` and `grpc_cpp_plugin` for the build machine |
| `build-hdf5.sh`, `build-grpc.sh` | each library, through CMake and the `zig cc` wrappers in `bin/` |
| `merge-deps.sh` | every archive into one, `libxdyndeps_core.a` |
| `build-all.sh` | every step for one target, in order |
| `common.sh` | what varies by target, as a table |
| `pack.sh` | a built closure or the host tools as a release asset, and its line for `assets.sha256` |
| `build.zig` | how `zig build` finds a closure and the host tools |
