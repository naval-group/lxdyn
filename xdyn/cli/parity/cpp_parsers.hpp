#pragma once

#include <stddef.h>  // NOLINT(modernize-deprecated-headers): this header is C

#include "xdyn/c_api/xdyn.h"

// The C++ parsers behind one C signature each, for the parity test against the Zig ones. Each
// returns 0 when it parsed, 1 for the help, 2 on an error with its message in `error`; `out`
// borrows storage the next call reuses.
#ifdef __cplusplus
extern "C" {
#endif
int xdyn_cpp_parse_run(int argc, char** argv, xdyn_run_options* out, char* error, size_t size);
int xdyn_cpp_parse_cs(int argc, char** argv, xdyn_cs_options* out, char* error, size_t size);
int xdyn_cpp_parse_me(int argc, char** argv, xdyn_me_options* out, char* error, size_t size);
int xdyn_cpp_parse_waves(int argc, char** argv, xdyn_waves_options* out, char* error, size_t size);
int xdyn_cpp_parse_gz(int argc, char** argv, xdyn_gz_options* out, char* error, size_t size);
#ifdef __cplusplus
}
#endif
