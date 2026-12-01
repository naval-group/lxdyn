#!/bin/sh
# The websocket + JSON cosimulation API: the conversation of xdyn_grpc/tests/scenarios/cosim,
# over the other transport.
set -eu
. tools/scenario.sh

scenario json_cosim
demos

serve xdyn "$BIN/xdyn" serve-cs tutorial_01_falling_ball.yml --dt 0.1 -p 9002
wait_port 9002

uv run --quiet --script "$SRC/tests.py"
