"""Force, wave and controller models that xdyn calls over gRPC, and their clients."""

from importlib.metadata import version

# The release stamps lxdyn's version into the wheel; a checkout reports "0".
__version__ = version("lxdyn-grpc")
