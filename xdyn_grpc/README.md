# lxdyn-grpc

Write a force model, a sea or a controller in Python, and [xdyn](https://github.com/naval-group/lxdyn) calls it over gRPC at every step of a simulation. The package is also a client for xdyn's co-simulation and model exchange servers.

```sh
pip install lxdyn-grpc
```

It is pure Python, and talks to an `xdyn` running anywhere: the [container image](https://github.com/naval-group/lxdyn/pkgs/container/lxdyn), a release binary, or another machine.

## A force model

```python
import yaml

from xdyn_grpc.forces.force import AbstractForceModel, serve


class Spring(AbstractForceModel):
    def __init__(self, parameters: str, body_name: str, _):
        self.k = yaml.safe_load(parameters)["k"]
        self.body_name = body_name

    def get_parameters(self):
        return {"max_history_length": 0, "needs_wave_outputs": False, "required_commands": [],
                "frame": self.body_name, "x": 0, "y": 0, "z": 0, "phi": 0, "theta": 0, "psi": 0}

    def force(self, states, commands, wave_information, filtered_states):
        return {"Fx": -self.k * states.x[0], "Fy": 0, "Fz": 0, "Mx": 0, "My": 0, "Mz": 0,
                "extra_observations": {}}


serve(Spring)  # port 9002
```

xdyn calls it from a body's `external forces`, and passes the whole entry to the model as YAML:

```yaml
external forces:
  - name: spring
    model: grpc
    url: localhost:9002
    k: 60
```

`AbstractForceModel`'s docstrings describe every field of the states and wave information. Seas are in `xdyn_grpc.waves` and controllers in `xdyn_grpc.controllers`; the [examples](https://github.com/naval-group/lxdyn/tree/master/xdyn_grpc/examples) and the gRPC tutorials in [`test_data/tutorials/`](https://github.com/naval-group/lxdyn/tree/master/test_data/tutorials) run each kind.

## Versions

`lxdyn-grpc` has lxdyn's version. It speaks the `xdyn.v1` gRPC API, which every xdyn release serving `xdyn.v1` understands, whatever its version; [`proto/README.md`](https://github.com/naval-group/lxdyn/blob/master/proto/README.md) says what may change within it.

## License

EPL-2.0, in `LICENSE.md`; the copyright holders and contributors are in `NOTICE.md`.
