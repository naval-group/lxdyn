#!/bin/sh
# The first-party C and C++. The FMI headers are vendored in place and keep their upstream's style;
# a Python project's .venv holds its packages' headers.
set -eu
cd "$(dirname "$0")/.."

find xdyn ssc xdyn_wrapper_python xdyn_wrapper_fmi integration_tests \
    \( -path xdyn_wrapper_fmi/fmi2 -o -name .venv \) -prune \
    -o -type f \( -name '*.cpp' -o -name '*.hpp' -o -name '*.c' -o -name '*.h' \) -print
