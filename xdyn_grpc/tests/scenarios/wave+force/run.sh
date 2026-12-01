#!/bin/sh
# A Python force model that asks xdyn for the linearized wave spectrum, so the wave
# information makes a full round trip: tests.py -> xdyn -> model.py -> xdyn -> tests.py.
#
# xdyngrpc binds force models to 9002, so xdyn's cosimulation server takes 9003.
set -eu
. tools/scenario.sh

scenario wave+force
fixtures xdyn.yml

serve force_model "$PYTHON" "$REPO/xdyn_grpc/examples/wave+force/model.py"
wait_port 9002

serve xdyn "$BIN/xdyn" serve-cs xdyn.yml --dt 0.1 -g -p 9003
wait_port 9003

# `pytest` is a shell function here, so an assignment prefix would leak; export instead.
export xdyn_server_url=localhost:9003
pytest tests.py
