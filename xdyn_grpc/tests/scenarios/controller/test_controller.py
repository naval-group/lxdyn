"""A Python PID controller that xdyn calls over gRPC, on 9002."""

import sys


def test_the_heading_converges_on_both_setpoints(serve, run_xdyn, check, examples):
    serve("pid", sys.executable, examples / "controller/pid_controller.py", port=9002)
    run_xdyn("tutorial_11_gRPC_controller.yml", "--dt", "1", "--tend", "500", "-o", "tutorial_11_gRPC_controller.hdf5")
    check("check_heading.py")


def test_issue_204_a_controller_runs_from_a_negative_tstart(serve, run_xdyn):
    # The packaged controller, where the heading test runs the example's.
    serve("controller", sys.executable, "-m", "xdyn_grpc.controllers.pid_controller", port=9002)
    run_xdyn("xdyn_param_issue_204.yml", "--dt", "0.1", "--tend", "-5.0", "--tstart", "-10.0")
