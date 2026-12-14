# tools

The scripts every component shares.

| File | Does | Command |
|---|---|---|
| `lint.py` | tabs, each module's includes, `#pragma once`, clang-format and `zig fmt` | `mise run lint` |
| `format.sh` | clang-format over the first-party C and C++ | `mise run format` |
| `sources.sh` | lists the first-party C and C++ | |
| `tidy/` | clang-tidy over the compile database | `mise run tidy` |
| `gdb.sh`, `gdbinit` | gdb on a `-Ddebug` build, with `catchthrow` to stop on one exception type | `mise run gdb -- run_all_tests` |
| `build-dir.sh` | the build tree of a target, `build/<triple>` | |
| `check-release-version.sh` | fails unless a release tag matches `build.zig.zon` | |
