#!/usr/bin/env python3
"""Generate a Kconfig tree from the ParamGen JSON schema.

Usage:
    python3 npc/tools/ParamGen/gen_kconfig.py \
        --schema npc/params/schema/schema.json \
        --out npc/params/generated/Kconfig

The generator reads the authoritative schema manifest
(``npc/params/schema/schema.json``) plus its menu parts through
``paramlib.load_schema()``.  It does not open the stable ``npc/Kconfig``
wrapper, any source under ``npc/kconfig/``, or the previous generated files.
The output is written as an include-only top-level Kconfig plus one
``kconfig/part-NN.Kconfig`` file per top-level menu, so the schema is
demonstrably the single source of truth.

``npc/Kconfig`` is the stable entry point.  It owns ``mainmenu`` because the
Kconfig grammar only accepts ``mainmenu`` in the top-level file, then sources
``params/generated/Kconfig``.  The generated top-level file only contains
``source`` statements using paths relative to ``npc/`` (the srctree), which is
also how ``c_conf`` resolves them.

Determinism: no timestamps, host names or absolute paths are written; files
are emitted in schema order and repeated runs produce byte-identical output.

Unsupported schema constructs are reported, never silently dropped:
``generation_issues`` from the schema are copied into the generated header and
printed to stderr, and any layout reference that cannot be resolved is a hard
error.
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path
from typing import Any, Dict, List, Optional, Sequence, Set, Tuple

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

from paramlib import ParamError, REPO_ROOT, load_schema, read_json

TYPE_KEYWORDS = {"bool", "tristate", "int", "hex", "string"}
Y = "y"
DEFAULT_SOURCE_PREFIX = "params/generated"
SCHEMA_AUTHORITY = "npc/params/schema/schema.json"
DEFAULTS_HEADER_NAME = "NPCConfigDefaults.h"

# 板级 choice 来自目录扫描，不在 schema.json 手写。
NPC_ROOT = REPO_ROOT / "npc"
DEFAULT_BOARD_DIRECTORY = NPC_ROOT / "params/boards"
BOARD_PATH_PREFIX = "params/boards"
BOARD_PROFILE_CHOICE = "BOARD_PROFILE"
BOARD_JSON_SYMBOL = "BOARD_JSON"
BOARD_SYMBOL_PREFIX = "BOARD_"
DEFAULT_BOARD_NAME = "direct-npc"
BOARD_STEM_PATTERN = re.compile(r"^[A-Za-z][A-Za-z0-9_-]*$")
BOARD_FORMAT_PATTERN = re.compile(r"^[A-Za-z0-9_.+-]+$")
BOARD_REFERENCE_PATTERN = re.compile(r"^\$[A-Za-z_][A-Za-z0-9_]*$")
BOARD_MODES = ("direct", "soc")
BOARD_RAW_MODES = ("single", "mirror")
BOARD_FORMATS = ("elf", "raw", "c5")

# Defaults consumed by the C++ tools (NPCConfigGEN, KconfigContract and
# BuildTools).  The header is generated from the same schema as Kconfig so a
# conditional default can never be copied by hand into one tool and forgotten
# in another.  Only parameters that the tools actually fall back to are listed;
# adding one here is intentional, not automatic.
CPP_DEFAULTS_SYMBOLS: Tuple[str, ...] = (
    "NPC_RAM_BASE",
    "NPC_RAM_SIZE",
    "SBI_FW_BASE",
    "SBI_FW_SIZE",
    "SBI_NEXT_ADDR",
    "SBI_FDT_ADDR",
    "LINUX_INITRAMFS_ADDR",
    "NPC_UBOOT_EFI_APP_ADDR",
    "NPC_UBOOT_INITRAMFS_ADDR",
    "NPC_UBOOT_KERNEL_ADDR",
    "PMA_SOC_RESET_ADDR",
    "PMA_CLINT_BASE",
    "PMA_CLINT_SIZE",
    "PMA_SRAM_BASE",
    "PMA_SRAM_SIZE",
    "PMA_UART_BASE",
    "PMA_UART_SIZE",
    "PMA_SPI_BASE",
    "PMA_SPI_SIZE",
    "PMA_GPIO_BASE",
    "PMA_GPIO_SIZE",
    "PMA_KEYBOARD_BASE",
    "PMA_KEYBOARD_SIZE",
    "PMA_VGA_BASE",
    "PMA_VGA_SIZE",
    "PMA_MROM_BASE",
    "PMA_MROM_SIZE",
    "PMA_FLASH_BASE",
    "PMA_FLASH_SIZE",
    "PMA_PSRAM_BASE",
    "PMA_PSRAM_SIZE",
    "PMA_SDRAM_BASE",
    "PMA_SDRAM_SIZE",
    "PMA_CHIPLINK_MMIO_BASE",
    "PMA_CHIPLINK_MMIO_SIZE",
    "PMA_CHIPLINK_MEM_BASE",
    "PMA_CHIPLINK_MEM_SIZE",
    "PLIC_BASE",
    "PLIC_SIZE",
    "PLIC_SOURCES",
)


class GenerationError(Exception):
    """The schema cannot be represented as Kconfig without losing data."""


def quote_kconfig(text: str, *, where: str) -> str:
    """Quote a Kconfig string literal.

    Kconfig's lexer removes a backslash before the next character, so a
    literal backslash must be doubled.  Newlines inside prompts are not
    representable on one line and are reported instead of being flattened.
    """
    if "\n" in text:
        raise GenerationError(f"{where}: prompt contains a newline")
    if "$" in text:
        raise GenerationError(
            f"{where}: prompt contains '$' (Kconfig expands variables in "
            "quoted strings)"
        )
    return '"' + text.replace("\\", "\\\\").replace('"', '\\"') + '"'


def render_scalar(value: str, kind: str, kconfig_type: str, *, where: str) -> str:
    if kind == "symbol":
        return value
    if kconfig_type == "string":
        return quote_kconfig(value, where=where)
    if kconfig_type in ("bool", "tristate"):
        if value not in ("y", "n", "m"):
            raise GenerationError(f"{where}: invalid bool constant {value!r}")
        return value
    if kconfig_type in ("int", "hex"):
        return value
    raise GenerationError(f"{where}: unsupported Kconfig type {kconfig_type!r}")


def render_default(item: Dict[str, Any], kconfig_type: str, *, where: str) -> str:
    value = str(item["value"])
    kind = str(item.get("kind", "constant"))
    if kconfig_type == "string" and kind == "symbol":
        return value
    return render_scalar(value, kind, kconfig_type, where=where)


def help_lines(help_text: str, indent: int) -> List[str]:
    prefix = " " * (indent + 2)
    lines: List[str] = []
    for line in help_text.split("\n"):
        lines.append(prefix + line if line else "")
    return lines


def _board_integer(value: Any, *, field: str, path: Path) -> Any:
    if isinstance(value, bool):
        raise GenerationError(
            f"{path}: {field} must be an integer, 0x string or $KEY reference, "
            f"got {value!r}"
        )
    if isinstance(value, int):
        number = value
    elif isinstance(value, str):
        text = value.strip()
        if not text:
            raise GenerationError(f"{path}: {field} must not be empty")
        if text.startswith("$"):
            if not BOARD_REFERENCE_PATTERN.match(text):
                raise GenerationError(
                    f"{path}: {field} has invalid config reference {value!r}"
                )
            # 引用值由 C++ 生成器按 flat/派生配置解析，这里不猜测数值。
            return text
        try:
            number = int(text, 0)
        except ValueError as error:
            raise GenerationError(
                f"{path}: {field} must be an integer, 0x string or $KEY "
                f"reference, got {value!r}"
            ) from error
    else:
        raise GenerationError(
            f"{path}: {field} must be an integer, 0x string or $KEY reference, "
            f"got {value!r}"
        )
    if number < 0:
        raise GenerationError(f"{path}: {field} must not be negative")
    return number


def _board_text(value: Any, *, field: str, path: Path) -> str:
    if not isinstance(value, str) or not value.strip():
        raise GenerationError(f"{path}: {field} must be a non-empty string")
    return value.strip()


def _board_regions(value: Any, *, path: Path) -> List[Dict[str, Any]]:
    if not isinstance(value, list) or not value:
        raise GenerationError(f"{path}: regions must be a non-empty list")
    regions: List[Dict[str, Any]] = []
    names: Set[str] = set()
    for index, item in enumerate(value):
        where = f"regions[{index}]"
        if not isinstance(item, dict):
            raise GenerationError(f"{path}: {where} must be an object")
        for key in ("name", "base", "size", "kind"):
            if key not in item:
                raise GenerationError(f"{path}: {where} is missing {key!r}")
        name = _board_text(item["name"], field=f"{where}.name", path=path)
        if name in names:
            raise GenerationError(f"{path}: duplicate region name {name!r}")
        names.add(name)
        base = _board_integer(item["base"], field=f"{where}.base", path=path)
        size = _board_integer(item["size"], field=f"{where}.size", path=path)
        if isinstance(size, int) and size <= 0:
            raise GenerationError(f"{path}: {where}.size must be positive")
        if (
            isinstance(base, int)
            and isinstance(size, int)
            and base + size > 1 << 64
        ):
            raise GenerationError(f"{path}: {where} exceeds the 64-bit address space")
        kind = _board_text(item["kind"], field=f"{where}.kind", path=path)
        if kind not in ("ram", "rom", "flash"):
            raise GenerationError(
                f"{path}: {where}.kind must be ram, rom or flash, got {kind!r}"
            )
        regions.append({"name": name, "base": base, "size": size, "kind": kind})
    return regions


def _board_formats(value: Any, *, path: Path) -> List[str]:
    if not isinstance(value, list) or not value:
        raise GenerationError(f"{path}: formats must be a non-empty list")
    formats: List[str] = []
    for index, item in enumerate(value):
        if not isinstance(item, str) or not item.strip():
            raise GenerationError(
                f"{path}: formats[{index}] must be a non-empty string"
            )
        text = item.strip()
        if not BOARD_FORMAT_PATTERN.match(text):
            raise GenerationError(
                f"{path}: formats[{index}] has invalid characters: {text!r}"
            )
        if text not in BOARD_FORMATS:
            raise GenerationError(
                f"{path}: formats[{index}] must be one of "
                f"{', '.join(BOARD_FORMATS)}, got {text!r}"
            )
        if text in formats:
            raise GenerationError(f"{path}: duplicate format {text!r}")
        formats.append(text)
    return formats


def _board_raw(value: Any, *, regions: List[Dict[str, Any]], path: Path) -> Dict[str, Any]:
    if not isinstance(value, dict):
        raise GenerationError(f"{path}: raw must be an object")
    for key in ("mode", "regions"):
        if key not in value:
            raise GenerationError(f"{path}: raw is missing {key!r}")
    mode = _board_text(value["mode"], field="raw.mode", path=path)
    if mode not in BOARD_RAW_MODES:
        raise GenerationError(
            f"{path}: raw.mode must be single or mirror, got {mode!r}"
        )
    items = value["regions"]
    if not isinstance(items, list) or not items:
        raise GenerationError(f"{path}: raw.regions must be a non-empty list")
    region_names = {region["name"] for region in regions}
    names: List[str] = []
    for index, item in enumerate(items):
        where = f"raw.regions[{index}]"
        name = _board_text(item, field=where, path=path)
        if name not in region_names:
            raise GenerationError(f"{path}: {where} references unknown region {name!r}")
        if name in names:
            raise GenerationError(f"{path}: duplicate raw region {name!r}")
        names.append(name)
    if mode == "single" and len(names) != 1:
        raise GenerationError(
            f"{path}: raw.mode single requires exactly one region, got {len(names)}"
        )
    return {"mode": mode, "regions": names}


def _board_composite(
    value: Any, *, regions: List[Dict[str, Any]], path: Path
) -> Optional[Dict[str, Any]]:
    if value is None:
        return None
    if not isinstance(value, dict):
        raise GenerationError(f"{path}: composite must be an object")
    for key in ("StubBytes", "SizeOffset", "StubRegion", "PayloadRegion"):
        if key not in value:
            raise GenerationError(f"{path}: composite is missing {key!r}")
    stub_bytes = _board_integer(
        value["StubBytes"], field="composite.StubBytes", path=path
    )
    size_offset = _board_integer(
        value["SizeOffset"], field="composite.SizeOffset", path=path
    )
    if isinstance(stub_bytes, int) and stub_bytes <= 0:
        raise GenerationError(f"{path}: composite.StubBytes must be positive")
    if (
        isinstance(stub_bytes, int)
        and isinstance(size_offset, int)
        and size_offset >= stub_bytes
    ):
        raise GenerationError(
            f"{path}: composite.SizeOffset must be smaller than StubBytes"
        )
    region_names = {region["name"] for region in regions}
    stub_region = _board_text(
        value["StubRegion"], field="composite.StubRegion", path=path
    )
    payload_region = _board_text(
        value["PayloadRegion"], field="composite.PayloadRegion", path=path
    )
    for field, name in (
        ("composite.StubRegion", stub_region),
        ("composite.PayloadRegion", payload_region),
    ):
        if name not in region_names:
            raise GenerationError(f"{path}: {field} references unknown region {name!r}")
    return {
        "StubBytes": stub_bytes,
        "SizeOffset": size_offset,
        "StubRegion": stub_region,
        "PayloadRegion": payload_region,
    }


def load_boards(directory: Optional[Path] = None) -> List[Dict[str, Any]]:
    """扫描并校验板级 JSON；按文件名排序保证生成结果稳定。"""
    board_directory = (
        Path(directory) if directory is not None else DEFAULT_BOARD_DIRECTORY
    )
    if not board_directory.is_dir():
        raise GenerationError(f"board directory is missing: {board_directory}")
    files = sorted(board_directory.glob("*.json"), key=lambda item: item.name)
    if not files:
        raise GenerationError(f"no board JSON files found in {board_directory}")

    boards: List[Dict[str, Any]] = []
    names: Dict[str, str] = {}
    symbols: Dict[str, str] = {}
    for path in files:
        stem = path.stem
        if not BOARD_STEM_PATTERN.match(stem):
            raise GenerationError(
                f"{path}: invalid board file stem {stem!r}; use letters, digits, "
                "'_' or '-' and start with a letter"
            )
        symbol = BOARD_SYMBOL_PREFIX + stem.replace("-", "_").upper()
        if symbol in (BOARD_PROFILE_CHOICE, BOARD_JSON_SYMBOL):
            raise GenerationError(f"{path}: board symbol {symbol} is reserved")
        if symbol in symbols:
            raise GenerationError(
                f"{path}: board symbol {symbol} collides with {symbols[symbol]}"
            )
        symbols[symbol] = str(path)

        try:
            data = read_json(path)
        except ParamError as error:
            raise GenerationError(str(error)) from error
        if not isinstance(data, dict):
            raise GenerationError(f"{path}: board root must be an object")

        if "name" not in data:
            raise GenerationError(f"{path}: missing field 'name'")
        name = _board_text(data["name"], field="name", path=path)
        if name in names:
            raise GenerationError(
                f"{path}: duplicate board name {name!r} (already defined by {names[name]})"
            )
        names[name] = str(path)

        description = data.get("description")
        if description is None:
            description = name
        else:
            description = _board_text(description, field="description", path=path)
        if "\n" in description:
            raise GenerationError(f"{path}: description must be a single line")

        if "mode" not in data:
            raise GenerationError(f"{path}: missing field 'mode'")
        mode = _board_text(data["mode"], field="mode", path=path)
        if mode not in BOARD_MODES:
            raise GenerationError(
                f"{path}: mode must be direct or soc, got {mode!r}"
            )

        if "reset" not in data:
            raise GenerationError(f"{path}: missing field 'reset'")
        reset = _board_integer(data["reset"], field="reset", path=path)

        if "EntryPolicy" not in data:
            raise GenerationError(f"{path}: missing field 'EntryPolicy'")
        entry_policy = _board_text(data["EntryPolicy"], field="EntryPolicy", path=path)
        if entry_policy not in ("require-reset", "require-in-executable", "allow-any"):
            raise GenerationError(
                f"{path}: EntryPolicy must be require-reset, "
                f"require-in-executable or allow-any, got {entry_policy!r}"
            )

        if "CachePadding" not in data:
            raise GenerationError(f"{path}: missing field 'CachePadding'")
        cache_padding = _board_integer(
            data["CachePadding"], field="CachePadding", path=path
        )

        if "regions" not in data:
            raise GenerationError(f"{path}: missing field 'regions'")
        regions = _board_regions(data["regions"], path=path)

        if "formats" not in data:
            raise GenerationError(f"{path}: missing field 'formats'")
        formats = _board_formats(data["formats"], path=path)

        if "raw" not in data:
            raise GenerationError(f"{path}: missing field 'raw'")
        raw = _board_raw(data["raw"], regions=regions, path=path)

        composite = _board_composite(
            data.get("composite"), regions=regions, path=path
        )
        if composite is not None and "c5" not in formats:
            raise GenerationError(
                f"{path}: composite requires 'c5' in formats"
            )

        boards.append(
            {
                "name": name,
                "description": description,
                "mode": mode,
                "reset": reset,
                "EntryPolicy": entry_policy,
                "CachePadding": cache_padding,
                "regions": regions,
                "formats": formats,
                "raw": raw,
                "composite": composite,
                "path": f"{BOARD_PATH_PREFIX}/{path.name}",
                "symbol": symbol,
                "stem": stem,
            }
        )
    return boards


def default_board(boards: Sequence[Dict[str, Any]]) -> Dict[str, Any]:
    if not boards:
        raise GenerationError("at least one board profile is required")
    for board in boards:
        if board["name"] == DEFAULT_BOARD_NAME or board["stem"] == DEFAULT_BOARD_NAME:
            return board
    return boards[0]


class Emitter:
    def __init__(self, schema: Dict[str, Any]) -> None:
        self.schema = schema
        self.parameters: Dict[str, Dict[str, Any]] = {
            entry["name"]: entry for entry in schema.get("parameters", [])
        }
        self.choices: Dict[str, Dict[str, Any]] = {
            entry["id"]: entry for entry in schema.get("choices", [])
        }
        self.referenced_symbols: Set[str] = set()
        self.referenced_choices: Set[str] = set()
        self.issues: List[Dict[str, str]] = list(
            schema.get("generation_issues", [])
        )

    # -- lookup ---------------------------------------------------------

    def parameter(self, name: str) -> Dict[str, Any]:
        try:
            entry = self.parameters[name]
        except KeyError as error:
            raise GenerationError(f"layout references unknown symbol {name!r}") from error
        self.referenced_symbols.add(name)
        return entry

    def choice(self, choice_id: str) -> Dict[str, Any]:
        try:
            entry = self.choices[choice_id]
        except KeyError as error:
            raise GenerationError(
                f"layout references unknown choice {choice_id!r}"
            ) from error
        self.referenced_choices.add(choice_id)
        return entry

    def board_items(self, boards: Sequence[Dict[str, Any]]) -> List[Dict[str, Any]]:
        """把目录扫描结果注册成普通 schema 参数/choice 并返回布局节点。"""
        if not boards:
            raise GenerationError("at least one board profile is required")
        for symbol in (BOARD_PROFILE_CHOICE, BOARD_JSON_SYMBOL):
            if symbol in self.parameters or symbol in self.choices:
                raise GenerationError(f"board symbol {symbol} conflicts with schema")

        options: List[str] = []
        defaults: List[Dict[str, Any]] = []
        for board in boards:
            symbol = board["symbol"]
            if symbol in self.parameters or symbol in self.choices:
                raise GenerationError(
                    f"board symbol {symbol} conflicts with schema"
                )
            self.parameters[symbol] = {
                "name": symbol,
                "type": "bool",
                "kconfig_type": "bool",
                "prompt": board["description"],
                "defaults": [],
            }
            options.append(symbol)
            defaults.append(
                {"value": board["path"], "condition_local": symbol}
            )

        self.choices[BOARD_PROFILE_CHOICE] = {
            "id": BOARD_PROFILE_CHOICE,
            "name": BOARD_PROFILE_CHOICE,
            "prompt": "板级配置",
            "defaults": [{"value": default_board(boards)["symbol"]}],
            "options_in_order": options,
        }
        self.parameters[BOARD_JSON_SYMBOL] = {
            "name": BOARD_JSON_SYMBOL,
            "type": "string",
            "kconfig_type": "string",
            "defaults": defaults,
        }
        return [
            {"kind": "choice", "id": BOARD_PROFILE_CHOICE},
            {"kind": "symbol", "name": BOARD_JSON_SYMBOL},
        ]

    # -- properties -----------------------------------------------------

    def emit_condition(self, lines: List[str], keyword: str, condition: Any, indent: int) -> None:
        if condition is None:
            return
        text = str(condition)
        if text == Y:
            return
        if "choice:" in text or "<choice" in text:
            raise GenerationError(
                f"{keyword}: choice reference leaked into a local condition: {text}"
            )
        lines.append(" " * indent + f"{keyword} {text}")

    def emit_help(self, lines: List[str], entry: Dict[str, Any], indent: int) -> None:
        help_text = entry.get("help")
        if help_text is None:
            return
        lines.append(" " * indent + "help")
        lines.extend(help_lines(help_text, indent))

    def emit_symbol(self, name: str, lines: List[str], indent: int) -> None:
        entry = self.parameter(name)
        kconfig_type = entry.get("kconfig_type") or entry.get("type")
        if kconfig_type not in TYPE_KEYWORDS:
            raise GenerationError(
                f"{name}: unsupported Kconfig type {kconfig_type!r}"
            )
        prompt = entry.get("prompt")
        prompt_condition = entry.get("prompt_condition_local")
        prefix = " " * indent
        keyword = "menuconfig" if entry.get("is_menuconfig") else "config"
        lines.append(f"{prefix}{keyword} {name}")
        if prompt is not None:
            quoted = quote_kconfig(prompt, where=f"{name} prompt")
            line = f"{prefix}  {kconfig_type} {quoted}"
            if prompt_condition and prompt_condition != Y:
                if "choice:" in prompt_condition or "<choice" in prompt_condition:
                    raise GenerationError(
                        f"{name}: choice reference in prompt condition"
                    )
                line += f" if {prompt_condition}"
            lines.append(line)
        else:
            lines.append(f"{prefix}  {kconfig_type}")
        self.emit_condition(
            lines, "depends on", entry.get("depends_on_local"), indent + 2
        )
        for item in entry.get("defaults", []):
            line = (
                f"{prefix}  default "
                f"{render_default(item, kconfig_type, where=f'{name} default')}"
            )
            condition = item.get("condition_local")
            if condition and condition != Y:
                if "choice:" in condition or "<choice" in condition:
                    raise GenerationError(
                        f"{name}: choice reference in default condition"
                    )
                line += f" if {condition}"
            lines.append(line)
        for item in entry.get("range", []):
            line = (
                f"{prefix}  range {item['min']} {item['max']}"
            )
            condition = item.get("condition_local")
            if condition and condition != Y:
                line += f" if {condition}"
            lines.append(line)
        for item in entry.get("selects", []):
            line = f"{prefix}  select {item['target']}"
            condition = item.get("condition_local")
            if condition and condition != Y:
                line += f" if {condition}"
            lines.append(line)
        for item in entry.get("implies", []):
            line = f"{prefix}  imply {item['target']}"
            condition = item.get("condition_local")
            if condition and condition != Y:
                line += f" if {condition}"
            lines.append(line)
        self.emit_help(lines, entry, indent + 2)

    def emit_choice(self, choice_id: str, lines: List[str], indent: int) -> None:
        entry = self.choice(choice_id)
        prefix = " " * indent
        name = entry.get("name")
        lines.append(f"{prefix}choice" + (f" {name}" if name else ""))
        prompt = entry.get("prompt")
        if prompt is not None:
            quoted = quote_kconfig(prompt, where=f"choice {choice_id} prompt")
            line = f"{prefix}  prompt {quoted}"
            condition = entry.get("prompt_condition_local")
            if condition and condition != Y:
                line += f" if {condition}"
            lines.append(line)
        self.emit_condition(
            lines, "depends on", entry.get("depends_on_local"), indent + 2
        )
        visible = entry.get("visible_if")
        if visible and visible != Y:
            self.emit_condition(lines, "visible if", visible, indent + 2)
        for item in entry.get("defaults", []):
            line = f"{prefix}  default {item['value']}"
            condition = item.get("condition_local")
            if condition and condition != Y:
                line += f" if {condition}"
            lines.append(line)
        self.emit_help(lines, entry, indent + 2)
        for option in entry.get("options_in_order", entry.get("options", [])):
            self.emit_symbol(option, lines, indent + 2)
        lines.append(f"{prefix}endchoice")

    def emit_menu(self, item: Dict[str, Any], lines: List[str], indent: int) -> None:
        prefix = " " * indent
        prompt = item.get("prompt", "")
        lines.append(
            f"{prefix}menu {quote_kconfig(prompt, where='menu prompt')}"
        )
        self.emit_condition(
            lines, "depends on", item.get("depends_on_local"), indent + 2
        )
        visible = item.get("visible_if")
        if visible and visible != Y:
            self.emit_condition(lines, "visible if", visible, indent + 2)
        for child in item.get("items", []):
            self.emit_node(child, lines, indent + 2)
        lines.append(f"{prefix}endmenu")

    def emit_comment(self, item: Dict[str, Any], lines: List[str], indent: int) -> None:
        prefix = " " * indent
        lines.append(
            f"{prefix}comment "
            f"{quote_kconfig(item.get('prompt', ''), where='comment prompt')}"
        )
        self.emit_condition(
            lines, "depends on", item.get("depends_on_local"), indent + 2
        )

    def emit_node(self, item: Dict[str, Any], lines: List[str], indent: int) -> None:
        kind = item.get("kind")
        if kind == "menu":
            self.emit_menu(item, lines, indent)
        elif kind == "comment":
            self.emit_comment(item, lines, indent)
        elif kind == "symbol":
            self.emit_symbol(item["name"], lines, indent)
            for child in item.get("items", []):
                self.emit_node(child, lines, indent)
        elif kind == "choice":
            self.emit_choice(item["id"], lines, indent)
        else:
            raise GenerationError(
                f"unsupported layout item {kind!r} at "
                f"{item.get('file', '?')}:{item.get('line', '?')}"
            )

    def check_complete(self) -> None:
        unused_symbols = sorted(set(self.parameters) - self.referenced_symbols)
        unused_choices = sorted(set(self.choices) - self.referenced_choices)
        if unused_symbols:
            raise GenerationError(
                "schema parameters are not referenced by the layout: "
                + ", ".join(unused_symbols[:20])
            )
        if unused_choices:
            raise GenerationError(
                "schema choices are not referenced by the layout: "
                + ", ".join(unused_choices[:20])
            )


def build_outputs(
    schema: Dict[str, Any],
    *,
    source_prefix: str = DEFAULT_SOURCE_PREFIX,
    board_directory: Optional[Path] = None,
) -> Dict[str, str]:
    layout = schema.get("layout")
    if not isinstance(layout, dict):
        raise GenerationError("schema has no layout object; regenerate with gen_schema.py")
    emitter = Emitter(schema)
    top_items = layout.get("items", [])
    if not isinstance(top_items, list):
        raise GenerationError("schema layout.items must be a list")
    boards = load_boards(board_directory)
    board_items = emitter.board_items(boards)

    part_files: List[Tuple[str, List[str]]] = []
    if not top_items:
        body: List[str] = []
        for item in board_items:
            emitter.emit_node(item, body, 0)
        part_files.append(("kconfig/part-00.Kconfig", body))
    else:
        # 板级 choice 放在第一个顶层 menu 内，避免新增 schema 未声明的 part 文件。
        target_index = next(
            (
                index
                for index, item in enumerate(top_items)
                if isinstance(item, dict) and item.get("kind") == "menu"
            ),
            0,
        )
        for index, item in enumerate(top_items):
            body = []
            if index == target_index:
                if isinstance(item, dict) and item.get("kind") == "menu":
                    item = dict(item)
                    item["items"] = list(item.get("items", [])) + board_items
                    emitter.emit_node(item, body, 0)
                else:
                    emitter.emit_node(item, body, 0)
                    for board_item in board_items:
                        emitter.emit_node(board_item, body, 0)
            else:
                emitter.emit_node(item, body, 0)
            part_files.append((f"kconfig/part-{index:02d}.Kconfig", body))

    emitter.check_complete()

    header = [
        "# Generated by npc/tools/ParamGen/gen_kconfig.py",
        "# Source of truth: npc/params/schema/schema.json",
        "# Do not edit by hand; regenerate from schema.json instead.",
        "# This file is included by npc/Kconfig and has no mainmenu of its own.",
        (
            f"# schema_version={schema.get('schema_version')} "
            f"parameters={len(schema.get('parameters', []))} "
            f"choices={len(schema.get('choices', []))} "
            f"menus={len(schema.get('menus', []))}"
        ),
        f"# board_profiles={len(boards)} source={BOARD_PATH_PREFIX}",
    ]
    if emitter.issues:
        header.append(f"# generation_issues={len(emitter.issues)}")
        for issue in emitter.issues:
            header.append(
                "# ISSUE "
                f"{issue.get('kind')}: {issue.get('subject')}: "
                f"{issue.get('detail')}"
            )
    header.append("")

    root: List[str] = list(header)
    mainmenu = layout.get("mainmenu")
    if mainmenu:
        # mainmenu is legal only in the top-level Kconfig file.  npc/Kconfig
        # carries it; keep the generated tree include-only so c_conf accepts
        # the same files when they are sourced.
        root.append(
            "# mainmenu is declared by npc/Kconfig: "
            + quote_kconfig(mainmenu, where="mainmenu")
        )
    prefix = source_prefix.strip("/")
    if not prefix:
        raise GenerationError("source prefix must not be empty")
    for path, _body in part_files:
        root.append(f'source "{prefix}/{path}"')
    root.append("")

    outputs: Dict[str, str] = {"Kconfig": "\n".join(root)}
    for path, body in part_files:
        part_header = [
            "# Generated by npc/tools/ParamGen/gen_kconfig.py",
            f"# Schema part: {path}"
            + (
                f" (menu {body[0].strip()[5:]})"
                if body and body[0].lstrip().startswith("menu ")
                else ""
            ),
            "# Do not edit by hand; regenerate from npc/params/schema/schema.json.",
            "",
        ]
        outputs[path] = "\n".join(part_header + body) + "\n"
    outputs["Kconfig"] = outputs["Kconfig"] + "\n"
    return outputs


def write_outputs(outputs: Dict[str, str], out: Path) -> List[Path]:
    """Write generated files without touching unchanged content.

    Refreshing mtimes on every invocation would make ``c_conf`` re-run for
    unrelated builds.  Keep existing files byte-for-byte when the schema did
    not change, and remove stale part files after a menu layout change.
    """
    out = out.resolve()
    out.parent.mkdir(parents=True, exist_ok=True)
    kconfig_dir = out.parent / "kconfig"
    kconfig_dir.mkdir(parents=True, exist_ok=True)
    written: List[Path] = []
    for relative, text in sorted(outputs.items()):
        path = out.parent / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        data = text.encode("utf-8")
        if path.exists() and path.read_bytes() == data:
            written.append(path)
            continue
        path.write_bytes(data)
        written.append(path)
    expected = {
        (out.parent / relative).resolve()
        for relative in outputs
        if relative.startswith("kconfig/")
    }
    for stale in sorted(kconfig_dir.glob("*.Kconfig")):
        if stale.resolve() not in expected:
            stale.unlink()
    return written


def _integer_literal(text: Any) -> Optional[int]:
    try:
        return int(str(text), 0)
    except (TypeError, ValueError):
        return None


def _is_numeric_symbol(expr: Any) -> bool:
    return (
        isinstance(expr, dict)
        and expr.get("op") == "symbol"
        and _integer_literal(expr.get("name")) is not None
    )


def _collect_expr_references(expr: Any, references: List[str]) -> None:
    """Collect free symbol names referenced by a schema condition."""
    if not isinstance(expr, dict):
        return
    op = expr.get("op")
    if op == "symbol":
        name = str(expr.get("name", ""))
        if _integer_literal(name) is None:
            references.append(name)
    elif op == "not":
        _collect_expr_references(expr.get("arg"), references)
    elif op in ("and", "or"):
        for argument in expr.get("args", []):
            _collect_expr_references(argument, references)
    elif op == "eq":
        for side in ("left", "right"):
            value = expr.get(side)
            if isinstance(value, dict) and not _is_numeric_symbol(value):
                _collect_expr_references(value, references)


def _render_condition(expr: Any) -> str:
    if not isinstance(expr, dict):
        raise GenerationError(f"unsupported default condition: {expr!r}")
    op = expr.get("op")
    if op == "const":
        value = str(expr.get("value"))
        if value == "y":
            return "true"
        if value == "n":
            return "false"
        literal = _integer_literal(value)
        if literal is not None:
            return f"({literal} != 0)"
        raise GenerationError(f"unsupported constant condition: {value!r}")
    if op == "symbol":
        name = str(expr.get("name"))
        literal = _integer_literal(name)
        if literal is not None:
            return str(literal)
        return f"({_cpp_default_name(name)} != 0)"
    if op == "not":
        return f"(!{_render_condition(expr.get('arg'))})"
    if op == "and":
        args = expr.get("args", [])
        if not args:
            raise GenerationError("empty 'and' condition")
        return "(" + " && ".join(_render_condition(arg) for arg in args) + ")"
    if op == "or":
        args = expr.get("args", [])
        if not args:
            raise GenerationError("empty 'or' condition")
        return "(" + " || ".join(_render_condition(arg) for arg in args) + ")"
    if op == "eq":
        left = _render_operand(expr.get("left"))
        right = _render_operand(expr.get("right"))
        return f"({left} == {right})"
    raise GenerationError(f"unsupported default condition op: {op!r}")


def _render_operand(expr: Any) -> str:
    if not isinstance(expr, dict):
        raise GenerationError(f"unsupported comparison operand: {expr!r}")
    op = expr.get("op")
    if op == "const":
        value = str(expr.get("value"))
        literal = _integer_literal(value)
        return str(literal) if literal is not None else value
    if op == "symbol":
        name = str(expr.get("name"))
        literal = _integer_literal(name)
        return str(literal) if literal is not None else _cpp_default_name(name)
    return _render_condition(expr)


def _render_default_value(item: Dict[str, Any]) -> str:
    value = str(item.get("value"))
    kind = str(item.get("kind", "constant"))
    if kind == "symbol":
        literal = _integer_literal(value)
        if literal is not None:
            return f"{hex(literal)}LL" if value.lower().startswith("0x") else f"{literal}LL"
        return f"({_cpp_default_name(value)})"
    if value == "y":
        return "1LL"
    if value == "n":
        return "0LL"
    literal = _integer_literal(value)
    if literal is not None:
        return f"{hex(literal)}LL" if value.lower().startswith("0x") else f"{literal}LL"
    return f"({value})"


# Words that must stay upper-case (or have a compound spelling) when a
# Kconfig symbol is projected into a C++ identifier.  Everything else uses
# UpperCamel capitalization.  This keeps abbreviations such as RAM/MMU/XLEN
# all-caps while still producing readable stems like "Linux" and "Address".
_CPP_DEFAULT_WORDS: Dict[str, str] = {
    "ADDR": "Address",
    "UBOOT": "UBoot",
    "NPC": "NPC",
    "RAM": "RAM",
    "SBI": "SBI",
    "FW": "FW",
    "FDT": "FDT",
    "EFI": "EFI",
    "PMA": "PMA",
    "SOC": "SOC",
    "CLINT": "CLINT",
    "SRAM": "SRAM",
    "UART": "UART",
    "SPI": "SPI",
    "GPIO": "GPIO",
    "VGA": "VGA",
    "MROM": "MROM",
    "PSRAM": "PSRAM",
    "SDRAM": "SDRAM",
    "MMIO": "MMIO",
    "MEM": "MEM",
    "CHIPLINK": "CHIPLINK",
    "PLIC": "PLIC",
    "FPGA": "FPGA",
    "XLEN": "XLEN",
}


def _cpp_default_name(symbol: str) -> str:
    return "".join(
        _CPP_DEFAULT_WORDS.get(part.upper(), part.capitalize())
        for part in symbol.split("_")
    )


def build_defaults_header(schema: Dict[str, Any]) -> str:
    """Generate the shared C++ fallback table from schema defaults.

    The generated functions mirror Kconfig's ordered ``default ... if`` list:
    the first matching condition wins.  The final return uses the last declared
    default so a tool that asks for a value in a configuration where the symbol
    is hidden still gets the generic branch instead of an uninitialized value.
    """
    parameters = {
        str(entry.get("name")): entry for entry in schema.get("parameters", [])
    }
    lines: List[str] = [
        "// Generated by npc/tools/ParamGen/gen_kconfig.py",
        "// Source of truth: npc/params/schema/schema.json",
        "// Do not edit by hand; regenerate from schema.json instead.",
        "//",
        "// Shared C++ fallbacks for NPCConfigGEN, KconfigContract and BuildTools.",
        "// Kconfig remains the runtime authority; these values are only used",
        "// when a tool consumes a partial/raw config that omits a symbol.",
        "#pragma once",
        "",
        "namespace npc::config_defaults {",
        "",
    ]
    for symbol in CPP_DEFAULTS_SYMBOLS:
        entry = parameters.get(symbol)
        if entry is None:
            raise GenerationError(
                f"defaults header references unknown schema parameter: {symbol}"
            )
        defaults = entry.get("defaults") or []
        if not defaults:
            raise GenerationError(
                f"defaults header parameter has no defaults: {symbol}"
            )
        references: List[str] = []
        if len(defaults) > 1:
            for item in defaults:
                _collect_expr_references(item.get("condition_expr"), references)
        for item in defaults:
            if item.get("kind") == "symbol":
                value = str(item.get("value"))
                if _integer_literal(value) is None and value not in ("y", "n"):
                    references.append(value)
        argument_names: List[str] = []
        for reference in references:
            name = _cpp_default_name(reference)
            if name not in argument_names:
                argument_names.append(name)
        lines.append(f"// {symbol}")
        if len(defaults) == 1:
            lines.append(f"//   default {defaults[0].get('value')} (tool fallback)")
        else:
            for item in defaults:
                condition = str(item.get("condition", ""))
                lines.append(
                    f"//   default {item.get('value')}"
                    + (f" if {condition}" if condition and condition != Y else "")
                )
        signature = ", ".join(f"long long {name}" for name in argument_names)
        lines.append(
            f"inline constexpr long long {_cpp_default_name(symbol)}"
            f"({signature})"
        )
        lines.append("{")
        if len(defaults) == 1:
            lines.append(f"    return {_render_default_value(defaults[0])};")
        else:
            for item in defaults:
                condition = _render_condition(item.get("condition_expr"))
                value = _render_default_value(item)
                if condition == "true":
                    lines.append(f"    return {value};")
                    break
                lines.append(f"    if ({condition}) {{")
                lines.append(f"        return {value};")
                lines.append("    }")
            else:
                fallback = _render_default_value(defaults[-1])
                lines.append(f"    return {fallback};")
        lines.append("}")
        lines.append("")
    lines.append("} // namespace npc::config_defaults")
    lines.append("")
    return "\n".join(lines)


def defaults_header_path(out: Path) -> Path:
    return out.resolve().parent / DEFAULTS_HEADER_NAME


def write_defaults_header(schema: Dict[str, Any], out: Path) -> Path:
    path = defaults_header_path(out)
    path.parent.mkdir(parents=True, exist_ok=True)
    data = build_defaults_header(schema).encode("utf-8")
    if not path.exists() or path.read_bytes() != data:
        path.write_bytes(data)
    return path


def check_defaults_header(schema: Dict[str, Any], out: Path) -> List[str]:
    path = defaults_header_path(out)
    try:
        expected = build_defaults_header(schema).encode("utf-8")
    except GenerationError as error:
        return [f"schema cannot generate defaults header: {error}"]
    if not path.is_file():
        return [f"generated defaults header is missing: {path}"]
    if path.read_bytes() != expected:
        return [f"generated defaults header is stale: {path}"]
    return []


def validate_schema_source(schema: Dict[str, Any]) -> List[str]:
    """Check that provenance metadata cannot point build tools at stale files.

    The pre-switch Kconfig tree is intentionally deleted.  ``source`` records
    that fact explicitly so a later edit does not accidentally reintroduce a
    second, hand-maintained Kconfig source tree or make a build tool open a
    path that no longer exists.
    """
    problems: List[str] = []
    source = schema.get("source")
    if not isinstance(source, dict):
        return ["schema.source is missing; cannot verify Kconfig provenance"]
    authority = source.get("authority")
    if authority != SCHEMA_AUTHORITY:
        problems.append(
            f"schema.source.authority must be {SCHEMA_AUTHORITY!r}, "
            f"got {authority!r}"
        )
    status = source.get("kconfig_files_status")
    if status not in ("legacy-deleted", "present"):
        problems.append(
            "schema.source.kconfig_files_status must be 'legacy-deleted' "
            f"or 'present', got {status!r}"
        )
    kconfig_files = source.get("kconfig_files")
    if not isinstance(kconfig_files, list) or any(
        not isinstance(relative, str) for relative in kconfig_files
    ):
        problems.append("schema.source.kconfig_files must be a string list")
        kconfig_files = []
    legacy_files = source.get("legacy_kconfig_files")
    if not isinstance(legacy_files, list) or any(
        not isinstance(relative, str) for relative in legacy_files
    ):
        problems.append(
            "schema.source.legacy_kconfig_files must be a string list"
        )
        legacy_files = []
    for relative in legacy_files:
        if (REPO_ROOT / relative).exists():
            problems.append(
                f"legacy Kconfig file still exists: {relative}; remove it or "
                "update schema.source.legacy_kconfig_files"
            )
    for relative in kconfig_files:
        if relative in legacy_files:
            continue
        if not (REPO_ROOT / relative).exists():
            problems.append(
                f"schema.source.kconfig_files entry is missing and not marked "
                f"legacy: {relative}"
            )
    allowed_provenance = set(kconfig_files)
    for entry in schema.get("parameters", []):
        if not isinstance(entry, dict):
            continue
        relative = entry.get("file")
        if not isinstance(relative, str) or not relative:
            continue
        if relative in allowed_provenance:
            continue
        if (REPO_ROOT / relative).exists():
            continue
        problems.append(
            f"parameter {entry.get('name', '?')}: provenance file is neither "
            f"present nor listed in schema.source.kconfig_files: {relative}"
        )
    generated = source.get("generated_kconfig_files", [])
    if not isinstance(generated, list) or any(
        not isinstance(relative, str) for relative in generated
    ):
        problems.append("schema.source.generated_kconfig_files must be a string list")
    return problems


def validate_stable_wrapper() -> List[str]:
    """Ensure npc/Kconfig remains a thin schema-generated entry point."""
    path = REPO_ROOT / "npc/Kconfig"
    if not path.is_file():
        return [f"stable Kconfig wrapper is missing: {path}"]
    text = path.read_text(encoding="utf-8")
    problems: List[str] = []
    if not any(
        line.strip().startswith("mainmenu ") for line in text.splitlines()
    ):
        problems.append("npc/Kconfig must declare mainmenu")
    if 'source "params/generated/Kconfig"' not in text:
        problems.append(
            'npc/Kconfig must source "params/generated/Kconfig"; it must not '
            "source the deleted npc/kconfig tree"
        )
    return problems


def validate_generated_metadata(
    schema: Dict[str, Any], out: Path, *, source_prefix: str
) -> List[str]:
    """Compare source.generated_kconfig_files with the real generated set."""
    source = schema.get("source") or {}
    declared = source.get("generated_kconfig_files")
    if not isinstance(declared, list):
        return ["schema.source.generated_kconfig_files must be a list"]
    out = out.resolve()
    try:
        outputs = build_outputs(schema, source_prefix=source_prefix)
    except GenerationError:
        return []
    actual: List[str] = []
    for relative in outputs:
        path = (out.parent / relative).resolve()
        try:
            actual.append(str(path.relative_to(REPO_ROOT)))
        except ValueError:
            # A migration snapshot written outside the repository does not
            # describe the repository's generated tree.
            return []
    if sorted(declared) != sorted(actual):
        missing = sorted(set(actual) - set(declared))
        extra = sorted(set(declared) - set(actual))
        problems = []
        if missing:
            problems.append(
                "schema.source.generated_kconfig_files is missing: "
                + ", ".join(missing)
            )
        if extra:
            problems.append(
                "schema.source.generated_kconfig_files has extra entries: "
                + ", ".join(extra)
            )
        return problems
    for relative in declared:
        if not (REPO_ROOT / relative).is_file():
            return [f"generated Kconfig file is missing: {relative}"]
    return []


def check_outputs(
    schema: Dict[str, Any], out: Path, *, source_prefix: str
) -> List[str]:
    """Return differences between schema and the generated Kconfig tree."""
    problems: List[str] = []
    try:
        outputs = build_outputs(schema, source_prefix=source_prefix)
    except GenerationError as error:
        return [f"schema cannot be generated: {error}"]
    out = out.resolve()
    for relative, text in sorted(outputs.items()):
        path = out.parent / relative
        if not path.is_file():
            problems.append(f"generated Kconfig file is missing: {path}")
        elif path.read_bytes() != text.encode("utf-8"):
            problems.append(f"generated Kconfig file is stale: {path}")
    expected = {(out.parent / relative).resolve() for relative in outputs}
    kconfig_dir = out.parent / "kconfig"
    if kconfig_dir.is_dir():
        for stale in sorted(kconfig_dir.glob("*.Kconfig")):
            if stale.resolve() not in expected:
                problems.append(f"unexpected generated Kconfig file: {stale}")
    return problems


def main(argv: Optional[Sequence[str]] = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--schema",
        default=str(REPO_ROOT / "npc/params/schema/schema.json"),
        help="ParamGen schema snapshot",
    )
    parser.add_argument(
        "--out",
        default=str(REPO_ROOT / "npc/params/generated/Kconfig"),
        help="generated top-level Kconfig path",
    )
    parser.add_argument(
        "--source-prefix",
        default=DEFAULT_SOURCE_PREFIX,
        help="source path prefix relative to npc/ (default: %(default)s)",
    )
    parser.add_argument(
        "--check",
        action="store_true",
        help=(
            "verify generated files match schema and provenance metadata; "
            "exit non-zero without writing anything on drift"
        ),
    )
    args = parser.parse_args(argv)

    schema_path = Path(args.schema)
    if not schema_path.is_absolute():
        schema_path = REPO_ROOT / schema_path
    try:
        schema = load_schema(schema_path)
    except ParamError as error:
        print(f"[param-kconfig] ERROR: {error}", file=sys.stderr)
        return 2
    problems = validate_schema_source(schema) + validate_stable_wrapper()
    if problems:
        for problem in problems:
            print(f"[param-kconfig] ERROR: {problem}", file=sys.stderr)
        return 1
    if args.check:
        problems = validate_generated_metadata(
            schema, Path(args.out), source_prefix=args.source_prefix
        )
        problems += check_outputs(
            schema, Path(args.out), source_prefix=args.source_prefix
        )
        problems += check_defaults_header(schema, Path(args.out))
        for problem in problems:
            print(f"[param-kconfig] CHECK FAILED: {problem}", file=sys.stderr)
        return 1 if problems else 0
    try:
        outputs = build_outputs(schema, source_prefix=args.source_prefix)
    except GenerationError as error:
        print(f"[param-kconfig] ERROR: {error}", file=sys.stderr)
        return 1
    written = write_outputs(outputs, Path(args.out))
    defaults_header = write_defaults_header(schema, Path(args.out))
    issues = schema.get("generation_issues", [])
    if issues:
        print(
            f"[param-kconfig] WARNING {len(issues)} schema generation issue(s); "
            "see the generated Kconfig header",
            file=sys.stderr,
        )
    print(
        f"[param-kconfig] wrote {written[0]} "
        f"({len(written) - 1} part file(s)) and {defaults_header.name}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
