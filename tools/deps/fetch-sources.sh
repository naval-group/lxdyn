#!/bin/sh
# Fetch every upstream source once into libcxx-src/, shared by every flavor.
set -e
FLAVOR=${1:-x86_64-linux-gnu}
. "$(dirname "$0")/common.sh"

clone() {  # $1 = url, $2 = tag, $3 = directory
  [ -d "$SRC/$3" ] || git clone --depth 1 --branch "$2" "$1" "$SRC/$3"
}

clone https://github.com/HDFGroup/hdf5 2.3.0 hdf5

# gRPC vendors abseil, protobuf, re2, c-ares, upb, boringssl and zlib. The closure builds all of
# them rather than resolving any from the host, so the submodules are not optional.
[ -d "$SRC/grpc" ] || git clone --depth 1 --branch v1.86.0 \
  --recurse-submodules --shallow-submodules https://github.com/grpc/grpc "$SRC/grpc"
