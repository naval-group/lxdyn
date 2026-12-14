#!/bin/sh
# Copy the gRPC and HDF5 trees the flake pins into $SRC once, writable, since the recipes build
# inside them. The flake sets $XDYN_SRC_GRPC and $XDYN_SRC_HDF5, in a closure derivation and in
# `nix develop .#deps` alike.
set -e
FLAVOR=${1:-x86_64-linux-gnu}
. "$(dirname "$0")/common.sh"

copy() {  # $1 = directory, $2 = pinned tree
  [ -d "$SRC/$1" ] && return
  [ -n "$2" ] || { echo "no pinned $1 tree: enter \`nix develop .#deps\`" >&2; exit 1; }
  cp -r "$2" "$SRC/$1"
  chmod -R u+w "$SRC/$1"
}

copy hdf5 "${XDYN_SRC_HDF5:-}"
# gRPC vendors abseil, protobuf, re2, c-ares, upb, boringssl and zlib, which the pin includes as
# submodules. The closure builds all of them rather than resolving any from the host.
copy grpc "${XDYN_SRC_GRPC:-}"
