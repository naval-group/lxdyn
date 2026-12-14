# /// script
# requires-python = "==3.14.*"
#
# [tool.uv]
# python-preference = "only-managed"
# ///
"""`mise run lint` and the flake's `lint` check: tabs, each module's includes, #pragma once and clang-format in the C and C++, zig fmt on the Zig."""

import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# Each module, then what its code may include from xdyn/: a module, or one header as module/Header.hpp; an unlisted module may include any.
INCLUDE_RULES = {
    # core/ builds a simulation from what it is handed, so it names the model interfaces only.
    "core": {
        "exceptions", "input", "mesh",
        "force_models/ForceModel.hpp", "wind_models/WindModel.hpp", "current_models/UWCurrentModel.hpp",
        "wave_models/SurfaceElevationInterface.hpp", "wave_models/SurfaceElevationGrid.hpp",
        "wave_models/DiscreteDirectionalWaveSpectrum.hpp",
    },
    "input": set(),
    "yaml_parser": {"exceptions", "input"},
    "force_models": {"core", "exceptions", "hydro_db", "input", "mesh", "yaml_parser"},
    "wind_models": {"core", "exceptions", "hydro_db", "input", "mesh", "yaml_parser"},
    "current_models": {"core", "exceptions", "hydro_db", "input", "mesh", "yaml_parser"},
    "wave_models": {"core", "exceptions", "hydro_db", "input", "mesh", "yaml_parser"},
}

# What only some modules may include: its name, its pattern, the files it applies to, then those modules.
# The model folders sit below grpc/, so the gRPC models are registered above it.
ONLY_IN = [
    ("grpc/", r'#include "xdyn/grpc/', r"", {"grpc", "servers", "simulator_api"}),
    ("gRPC or protobuf headers", r'#include [<"]((grpc|grpcpp|google/protobuf)/|[a-z_]+\.(grpc\.)?pb\.h)', r"", {"grpc", "servers"}),
    ("yaml-cpp in a header", r'#include [<"]yaml-cpp/', r"\.h(pp)?$", {"yaml_parser"}),
]

XDYN_INCLUDE = re.compile(r'#include "xdyn/([a-z_]+)/([^"]+)"')
YAML_CPP = re.compile(r'#include [<"]yaml-cpp/')
DIRECTIVE = re.compile(r"^[ \t]*#")
PRAGMA_ONCE = re.compile(r"^[ \t]*#[ \t]*pragma[ \t]+once([ \t]|$)")
ZIG_SKIPPED = re.compile(r"^(\.zig-cache|zig-out|build|libcxx-.*|host-tools|\.venv)$")


def fail(found: list[str], why: str) -> None:
    print("\n".join(found))
    print(why)
    sys.exit(1)


def lines(path: Path) -> list[str]:
    return path.read_text(encoding="utf-8", errors="replace").splitlines()


def library_code(under: Path) -> list[Path]:
    return sorted(
        p for p in under.rglob("*")
        if p.suffix in {".cpp", ".hpp", ".h"} and "unit_tests" not in p.relative_to(ROOT).parts and p.is_file()
    )


def module_of(path: Path) -> str | None:
    parts = path.relative_to(ROOT / "xdyn").parts
    return parts[0] if len(parts) > 1 else None


def check_tabs() -> None:
    found = [
        f"{p.relative_to(ROOT)}:{line}"
        for p in sorted((ROOT / "xdyn").rglob("*"))
        if p.suffix in {".cpp", ".c", ".hpp", ".h"} and p.is_file()
        for line in lines(p) if "\t" in line
    ]
    if found:
        fail(found, "Tabs found in the lines shown above.")
    print("Repo passed no-tabs check.")


def check_includes() -> None:
    broken = []
    for module, allowed in INCLUDE_RULES.items():
        for p in library_code(ROOT / "xdyn" / module):
            for n, line in enumerate(lines(p), 1):
                for m in XDYN_INCLUDE.finditer(line):
                    folder, header = m[1], f"{m[1]}/{m[2]}"
                    if folder != module and folder not in allowed and header not in allowed:
                        broken.append(f"{p.relative_to(ROOT)}:{n}:{m[0]}")
    if broken:
        fail(broken, "The includes above break tools/lint.py's INCLUDE_RULES.")

    code = library_code(ROOT / "xdyn")
    for name, pattern, files, allowed in ONLY_IN:
        found = [
            str(p.relative_to(ROOT)) for p in code
            if re.search(files, str(p.relative_to(ROOT)))
            and module_of(p) not in allowed and module_of(p) is not None
            and any(re.search(pattern, line) for line in lines(p))
        ]
        if found:
            fail(found, f"The files above include {name}; only {' '.join(sorted(allowed))} may.")
    in_core = [
        f"{p.relative_to(ROOT)}:{n}:{line}"
        for p in library_code(ROOT / "xdyn" / "core")
        for n, line in enumerate(lines(p), 1) if YAML_CPP.search(line)
    ]
    if in_core:
        fail(in_core, "core/ includes yaml-cpp above; it works on parsed input only.")
    print("Every module includes only what the include rules allow.")


def check_pragma_once() -> None:
    # One line, no name to keep unique or in step with a move.
    sources = subprocess.run(["sh", "tools/sources.sh"], cwd=ROOT, check=True, capture_output=True, text=True).stdout
    unguarded = [
        header for header in sources.split()
        if header.endswith((".h", ".hpp"))
        and not PRAGMA_ONCE.match(next((line for line in lines(ROOT / header) if DIRECTIVE.match(line)), ""))
    ]
    if unguarded:
        fail(unguarded, "These headers do not start with #pragma once as their first directive.")
    print("Every header starts with #pragma once.")


def check_clang_format() -> None:
    if subprocess.run(["sh", "tools/format.sh", "--dry-run", "--Werror"], cwd=ROOT).returncode:
        sys.exit(1)
    print("C and C++ passed clang-format.")


def zig_files(under: Path) -> list[str]:
    found = []
    for p in sorted(under.iterdir()):
        if p.is_dir() and not ZIG_SKIPPED.match(p.name):
            found += zig_files(p)
        elif p.suffix == ".zig":
            found.append(str(p.relative_to(ROOT)))
    return found


def check_zig() -> None:
    files = zig_files(ROOT)
    if subprocess.run(["zig", "fmt", "--check", "build.zig.zon", *files], cwd=ROOT).returncode:
        sys.exit(1)
    # ast-check adds what AstGen rejects to what fmt parses, such as an unused local.
    for f in files:
        if subprocess.run(["zig", "ast-check", f], cwd=ROOT, stdout=subprocess.DEVNULL).returncode:
            sys.exit(1)
    print("Zig passed zig fmt and ast-check.")


if __name__ == "__main__":
    # In order with the tools' own output, which goes straight to the terminal.
    sys.stdout.reconfigure(line_buffering=True)
    check_tabs()
    check_includes()
    check_pragma_once()
    check_clang_format()
    check_zig()
