#!/bin/sh
# Headers only: every Boost library xdyn uses is header-only, so nothing here is compiled.
set -e
FLAVOR=${1:-x86_64-linux-gnu}
. "$(dirname "$0")/common.sh"

cp -R "$SRC/boost_1_92_0/boost" "$DEPS/install/include/"
