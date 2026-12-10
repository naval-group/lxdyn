#!/bin/sh
# Merge the closure into one archive, libxdyndeps_core.a, which every target links.
# The abseil/gRPC graph is circular and lld resolves on demand inside a single archive. Getting
# thirty separate .a files into a working order is the alternative.
set -e
FLAVOR=${1:-x86_64-linux-gnu}
. "$(dirname "$0")/common.sh"

LIB=$DEPS/install/lib

# *.dll.a is excluded because the bundled zlib builds a DLL unconditionally, and merging its
# import library would bind every executable to a DLL at runtime.
core=$(ls "$LIB"/*.a | grep -v '\.dll\.a$')

rm -f "$DEPS/libxdyndeps_core.a"
{ echo "create $DEPS/libxdyndeps_core.a"
  for a in $core; do echo "addlib $a"; done
  echo save
  echo end
} | zig ar -M

echo "$FLAVOR core: $(zig ar t "$DEPS/libxdyndeps_core.a" | wc -l) members"
