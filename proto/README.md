# proto

xdyn's gRPC API, in two directions.

- **xdyn serves** `cosimulation.proto` (`xdyn serve-cs`), `model_exchange.proto` (`xdyn serve-me`) and `wave_grpc.proto` (`xdyn serve-waves`).
- **xdyn calls** `force.proto`, `wave_grpc.proto` and `controller.proto`: a force model, a sea or a controller a user writes, in Python with [`lxdyn-grpc`](../xdyn_grpc/) or in any language gRPC supports.

`wave_types.proto` holds the messages the wave and force services share.

## Compatibility

Every file declares `package xdyn.v1;`, so a method's name on the wire carries the version: `/xdyn.v1.Force/force`. A client generated from these files works with every xdyn that serves `xdyn.v1`.

Within `xdyn.v1`, a change only adds: a field, a message or a method. A field is never renumbered, reused or retyped, and a removed field's number stays `reserved`.

A change that cannot be written that way goes to `xdyn.v2`, served beside `xdyn.v1`; the two then live in `proto/xdyn/v1/` and `proto/xdyn/v2/`. `lxdyn-grpc` carries lxdyn's version, not the package's.

In C++ the generated types are in `xdyn::v1`, and xdyn's code names them through the alias `proto` in [`xdyn/grpc/proto.hpp`](../xdyn/grpc/proto.hpp), so a new version changes that line.
