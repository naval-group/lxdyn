"""xdyn as a gRPC model-exchange server, on a model with a GM (metacentric height) output."""
# pylint: disable=C0111, invalid-name, old-style-class

import copy
import logging
import math
import unittest

import pytest

from xdyn_grpc.modelexchange import ModelExchangeEuler

SERVICE_NAME = "xdyn-test-client"

logging.basicConfig(
    format="%(asctime)s,%(msecs)d ["
    + SERVICE_NAME
    + "] - %(levelname)-4s [%(filename)s:%(lineno)d] %(message)s",
    datefmt="%d-%m-%Y:%H:%M:%S",
)
LOGGER = logging.getLogger(__name__)
LOGGER.setLevel(logging.INFO)

EPS = 1e-6


@pytest.fixture(autouse=True)
def xdyn_server(serve, xdyn):
    serve("xdyn", *xdyn, "serve-me", "tutorial_15_gm.yml", "--grpc", "-p", "9002", port=9002)


class Tests(unittest.TestCase):
    """All unit tests."""

    xdyn = ModelExchangeEuler("localhost:9002")
    def setUp(self):
        self.initial_state: dict[str, float] = {
            "t": 2,
            "x": 1,
            "y": 2,
            "z": 0,
            "u": 4,
            "v": 5,
            "w": 6,
            "p": 0,
            "q": 0,
            "r": 0,
            "phi": 0,
            "theta": 0,
            "psi": 0,
        }

    def d_dt(self, state):
        return self.xdyn.dx_dt(state, ["GM(TestShip)"])

    def test_can_get_extra_observations(self):
        """Extra observations should be available."""
        state0 = copy.deepcopy(self.initial_state)
        state1 = copy.deepcopy(self.initial_state)
        state1["phi"] = 10 * math.pi / 180
        assert "GM(TestShip)" in self.d_dt(state0)["extra_observations"]
        gm_t0 = self.d_dt(state0)["extra_observations"]["GM(TestShip)"]
        assert (
            self.d_dt(state0)["extra_observations"]["GM(TestShip)"] == gm_t0
        ), "Two consecutive evaluations with same inputs should yield the \
        same result."
        assert (
            self.d_dt(state1)["extra_observations"]["GM(TestShip)"] != gm_t0
        ), "GM should have changed."

