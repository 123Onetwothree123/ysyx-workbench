#!/usr/bin/env python3
"""Single source of truth for the standard RISC-V MMU geometries.

Sv32/Sv39/Sv48 are identified by a small, fixed set of fields: XLEN,
page-table levels, PTE width, page size, page-table page size and PTE format
name.  ParamGen consumes this module when it materializes profile predicates;
the C++ tools consume the mirrored table in ``tools/common/MMUGeometry.ixx``.

The two tables are deliberately small and are kept honest by
``check_cpp_header()``: the ParamGen selftest parses the C++ header and fails
if the canonical tuples drift.  This module has no third-party dependencies
and is safe to import from every ParamGen script.
"""

from __future__ import annotations

import re
from dataclasses import dataclass
from pathlib import Path
from typing import Dict, List, Optional


@dataclass(frozen=True)
class Geometry:
    """One concrete MMU geometry as projected from Kconfig."""

    XLEN: int
    Levels: int
    PTESize: int
    PageSize: int
    PageTableSize: int
    PTEFormat: str


# Canonical standard families.  These are the only geometries that may be
# advertised as a standard Linux mmu-type.
SV32 = Geometry(32, 2, 4, 4096, 4096, "riscv32")
SV39 = Geometry(64, 3, 8, 4096, 4096, "riscv64")
SV48 = Geometry(64, 4, 8, 4096, 4096, "riscv64")

STANDARD: Dict[str, Geometry] = {
    "sv32": SV32,
    "sv39": SV39,
    "sv48": SV48,
}

CPP_HEADER = Path(__file__).resolve().parents[1] / "common" / "MMUGeometry.ixx"


def geometry(family: str) -> Geometry:
    """Return the canonical geometry for ``sv32``/``sv39``/``sv48``."""
    try:
        return STANDARD[family.lower()]
    except KeyError as error:
        raise ValueError(f"unknown standard MMU family: {family!r}") from error


def default_geometry(xlen: int) -> Geometry:
    """XLEN-derived default family: RV32 -> Sv32, RV64 -> Sv39."""
    return SV32 if xlen == 32 else SV39


def standard_family(value: Geometry) -> Optional[str]:
    """Return the family name, or ``None`` when ``value`` is not standard."""
    for family, canonical in STANDARD.items():
        if value == canonical:
            return family
    return None


def is_standard_sv32(value: Geometry) -> bool:
    return value == SV32


def is_standard_sv39(value: Geometry) -> bool:
    return value == SV39


def is_standard_sv48(value: Geometry) -> bool:
    return value == SV48


def mmu_type_string(value: Geometry) -> str:
    """DTB ``mmu-type`` string, or ``""`` for a non-standard geometry."""
    family = standard_family(value)
    return f"riscv,{family}" if family is not None else ""


_CPP_GEOMETRY_RE = re.compile(
    r'kSv(32|39|48)\s*\{\s*'
    r"(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*"
    r'"([^"]+)"\s*\}'
)


def cpp_geometries(path: Optional[Path] = None) -> Dict[str, Geometry]:
    """Parse the canonical tuples from ``tools/common/MMUGeometry.ixx``."""
    header = Path(path) if path is not None else CPP_HEADER
    text = header.read_text(encoding="utf-8")
    found: Dict[str, Geometry] = {}
    for match in _CPP_GEOMETRY_RE.finditer(text):
        family = f"sv{match.group(1)}"
        found[family] = Geometry(
            XLEN=int(match.group(2)),
            Levels=int(match.group(3)),
            PTESize=int(match.group(4)),
            PageSize=int(match.group(5)),
            PageTableSize=int(match.group(6)),
            PTEFormat=match.group(7),
        )
    return found


def check_cpp_header(path: Optional[Path] = None) -> List[str]:
    """Return consistency problems between this module and the C++ header."""
    header = Path(path) if path is not None else CPP_HEADER
    if not header.is_file():
        return [f"{header}: shared C++ MMU geometry module is missing"]
    try:
        cpp = cpp_geometries(header)
    except OSError as error:
        return [f"{header}: cannot read shared C++ MMU geometry module: {error}"]
    problems: List[str] = []
    for family, canonical in STANDARD.items():
        actual = cpp.get(family)
        if actual is None:
            problems.append(f"{header}: missing canonical tuple for {family}")
        elif actual != canonical:
            problems.append(
                f"{header}: {family} tuple {actual} != Python {canonical}"
            )
    extra = sorted(set(cpp) - set(STANDARD))
    if extra:
        problems.append(
            f"{header}: Python mirror does not know family/families "
            + ", ".join(extra)
        )
    return problems
