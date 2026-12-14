#!/bin/sh
# Every recipe for one flavor, in order. Hours, and no step is incremental beyond what the
# underlying build system caches: re-running is cheap only where ninja makes it cheap.
set -e
FLAVOR=${1:-x86_64-linux-gnu}
HERE=$(dirname "$0")

for step in fetch-sources build-host-tools build-hdf5 build-grpc merge-deps; do
  echo "### $FLAVOR: $step"
  # Through `sh`, not directly: a recipe's executable bit is one more thing that has to survive
  # git's index and a store copy, and this loop does not need it to.
  sh "$HERE/$step.sh" "$FLAVOR"
done
