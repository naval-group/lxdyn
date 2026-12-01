#!/bin/sh
# The websocket + JSON cosimulation API -- the same conversation as xdyn_grpc/tests/scenarios/cosim, over
# the other transport. This is the only scenario that is not gRPC.
set -eu
. tools/scenario.sh

scenario json_cosim
demos

serve xdyn "$BIN/xdyn" serve-cs tutorial_01_falling_ball.yml --dt 0.1 -p 9002
wait_port 9002

pytest tests.py
