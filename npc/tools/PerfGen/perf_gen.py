#!/usr/bin/env python3
"""Generate npc.PerfSignals / npc.PerfTables C++ modules from perf JSON data.

The JSON files only carry data.  All C++ expressions live in the hand-written
npc.PerfTypes / npc.PerfBindings modules; this generator merely emits
references to them.
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

IDENT = re.compile(r"^[A-Za-z_]\w*$")
QUALIFIED = re.compile(r"^[A-Za-z_]\w*(?:::[A-Za-z_]\w*)*$")

PHASES = ("PRE", "POST")
TYPES = ("bool", "unsigned")

# kind -> CounterSampleKind
KINDS = {
    "counter": "Signal",
    "event": "EventClassified",
    "latency": "InterruptLatency",
    "text": "Signal",
    "internal": "Signal",
}

PRINT_GROUPS = {
    "None",
    "ReportTitle",
    "Overview",
    "Ratio",
    "IFU",
    "EXU",
    "IDU",
    "Trap",
    "BranchPrediction",
    "AXI",
    "InstructionMix",
    "CacheDetail",
    "Interrupt",
    "WriteBuffer",
    "CSR",
    "QueueBubble",
    "LSUFSM",
    "LSUState",
    "ICache",
    "DCache",
}

EVENT_BITS = {
    "PerfEventALU",
    "PerfEventMEM",
    "PerfEventCSR",
    "PerfEventBRANCH",
    "PerfEventJAL",
    "PerfEventJALR",
    "PerfEventAll",
}

class ValidationError(Exception):
    pass


def fail(where: str, message: str) -> None:
    raise ValidationError(f"{where}: {message}")


def load_json(path: Path) -> dict:
    try:
        return json.loads(path.read_text())
    except OSError as error:
        raise ValidationError(f"{path}: 无法读取: {error}") from error
    except json.JSONDecodeError as error:
        raise ValidationError(
            f"{path}: JSON 解析失败（第 {error.lineno} 行第 {error.colno} 列）: "
            f"{error.msg}"
        ) from error


def require_object(item, where: str) -> dict:
    if not isinstance(item, dict):
        fail(where, "条目必须是 JSON 对象")
    return item


def require_string(item: dict, key: str, where: str) -> str:
    value = item.get(key)
    if not isinstance(value, str):
        fail(where, f"缺少字符串字段 {key!r}")
    return value


def require_identifier(item: dict, key: str, where: str, *, qualified=False) -> str:
    value = require_string(item, key, where)
    pattern = QUALIFIED if qualified else IDENT
    if not pattern.fullmatch(value):
        fail(where, f"字段 {key!r} 不是合法 C++ 标识符: {value!r}")
    return value


def validate_signals(document: dict, path: Path) -> list[dict]:
    signals = document.get("signals")
    if not isinstance(signals, list):
        fail(str(path), "缺少 signals 数组")
    names: set[str] = set()
    result: list[dict] = []
    for index, raw in enumerate(signals):
        where = f"{path}:signals[{index}]"
        item = require_object(raw, where)
        phase = require_string(item, "phase", where)
        if phase not in PHASES:
            fail(where, f"phase 必须是 PRE/POST，实际为 {phase!r}")
        type_name = require_string(item, "type", where)
        if type_name not in TYPES:
            fail(where, f"type 必须是 bool/unsigned，实际为 {type_name!r}")
        name = require_identifier(item, "name", where)
        if name in names:
            fail(where, f"信号名重复: {name!r}")
        names.add(name)
        has_port = "port" in item
        has_special = "special" in item
        if has_port == has_special:
            fail(where, f"信号 {name!r} 必须且只能有 port/special 之一")
        if has_port:
            port = require_identifier(item, "port", where)
            source = ("port", port)
        else:
            special = require_identifier(item, "special", where)
            source = ("special", special)
        result.append(
            {
                "phase": phase,
                "type": type_name,
                "name": name,
                "source": source,
            }
        )
    return result


def validate_counters(document: dict, path: Path) -> list[dict]:
    counters = document.get("counters")
    if not isinstance(counters, list):
        fail(str(path), "缺少 counters 数组")

    ids: set[str] = set()
    names: set[str] = set()
    result: list[dict] = []
    for index, raw in enumerate(counters):
        where = f"{path}:counters[{index}]"
        item = require_object(raw, where)
        counter_id = require_identifier(item, "id", where)
        if counter_id in ids:
            fail(where, f"计数器 Id 重复: {counter_id!r}")
        ids.add(counter_id)
        name = require_identifier(item, "name", where)
        if name in names:
            fail(where, f"计数器 name 重复: {name!r}")
        names.add(name)
        kind = require_string(item, "kind", where)
        if kind not in KINDS:
            fail(where, f"未知 kind {kind!r}，允许 {sorted(KINDS)}")
        sample_kind = KINDS[kind]

        has_enabled = "enabled" in item
        has_binding = "enabled_binding" in item
        if has_enabled == has_binding:
            fail(where, f"计数器 {counter_id!r} 必须且只能有 enabled/enabled_binding 之一")
        enabled = None
        if has_enabled:
            enabled = require_identifier(item, "enabled", where, qualified=True)
        else:
            enabled = require_identifier(item, "enabled_binding", where)
            enabled = f"npc::perf::Enabled_{enabled}"

        sample = None
        event_bit = None
        if kind in ("counter", "text", "internal"):
            sample = require_identifier(item, "sample", where)
            sample = f"npc::perf::Sample_{sample}"
        elif kind == "event":
            event_bit = require_identifier(item, "event_bit", where, qualified=True)
            if event_bit not in EVENT_BITS:
                fail(
                    where,
                    f"event_bit 必须是 npc.PerfTypes 中的 PerfEvent* 符号，"
                    f"实际为 {event_bit!r}",
                )
        group = require_identifier(item, "group", where)
        if group not in PRINT_GROUPS:
            fail(where, f"group 不是 PrintGroup 枚举名: {group!r}")
        print_label = require_string(item, "print_label", where)
        result.append(
            {
                "id": counter_id,
                "name": name,
                "kind": kind,
                "sample_kind": sample_kind,
                "enabled": enabled,
                "sample": sample,
                "event_bit": event_bit,
                "group": group,
                "print_label": print_label,
            }
        )
    return result


def cpp_string(value: str) -> str:
    return json.dumps(value, ensure_ascii=False)


def header() -> str:
    return (
        "// 本文件由 tools/PerfGen/perf_gen.py 从 params/perf/*.json 生成。\n"
        "// 不要手工修改；请修改 JSON 数据源或手写 binding 后重新生成。\n\n"
    )


def generate_signals(signals: list[dict]) -> str:
    lines = [header(), "export module npc.PerfSignals;\n\n", "namespace npc\n{\n"]
    lines.append("export struct PerfSignals\n{\n")
    for signal in signals:
        lines.append(f"    {signal['type']} {signal['name']}{{}};\n")
    lines.append("};\n}\n")
    return "".join(lines)


def generate_tables(signals: list[dict], counters: list[dict]) -> str:
    out: list[str] = [header()]
    out.append("export module npc.PerfTables;\n\n")
    out.append("import std;\n")
    out.append("import npc.NPCConfig;\n")
    out.append("import npc.PerfSignals;\n")
    out.append("import npc.PerfTypes;\n")
    out.append("import npc.PerfBindings;\n")
    out.append("export import npc.PerfSignals;\n")
    out.append("export import npc.PerfTypes;\n\n")
    out.append("namespace npc\n{\n")

    out.append("export enum class CounterId : std::size_t\n{\n")
    for counter in counters:
        out.append(f"    {counter['id']},\n")
    out.append("    Count,\n};\n\n")
    out.append(
        "export inline constexpr std::size_t CounterCount{\n"
        "    static_cast<std::size_t>(CounterId::Count)};\n\n"
    )

    out.append(
        "export struct CounterDescriptor\n"
        "{\n"
        "    bool Enabled;\n"
        "    CounterSampleKind SampleKind;\n"
        "    CounterId Id;\n"
        "    std::size_t (*Sample)(const PerfSignals &);\n"
        "    unsigned EventBit;\n"
        "    std::string_view Name;\n"
        "    PrintGroup Group;\n"
        "    std::string_view PrintLabel;\n"
        "};\n\n"
    )

    out.append("export inline constexpr CounterDescriptor CounterDescriptors[]{\n")
    for counter in counters:
        sample = counter["sample"] if counter["sample"] else "nullptr"
        event_bit = counter["event_bit"] if counter["event_bit"] else "0U"
        out.append(
            "    {.Enabled = " + counter["enabled"] + ",\n"
            "     .SampleKind = CounterSampleKind::" + counter["sample_kind"] + ",\n"
            "     .Id = CounterId::" + counter["id"] + ",\n"
            "     .Sample = " + sample + ",\n"
            "     .EventBit = " + event_bit + ",\n"
            "     .Name = " + cpp_string(counter["name"]) + ",\n"
            "     .Group = PrintGroup::" + counter["group"] + ",\n"
            "     .PrintLabel = " + cpp_string(counter["print_label"]) + "},\n"
        )
    out.append("};\n\n")

    out.append(
        "export inline constexpr std::size_t CounterDescriptorCount{\n"
        "    std::size(CounterDescriptors)};\n\n"
        "static_assert(CounterDescriptorCount == CounterCount,\n"
        '              "descriptor table and CounterId must come from the same data");\n\n'
        "consteval bool DescriptorIdsMatchIndex() noexcept\n"
        "{\n"
        "    for (std::size_t index{0}; index < CounterDescriptorCount; ++index)\n"
        "    {\n"
        "        if (CounterDescriptors[index].Id != static_cast<CounterId>(index))\n"
        "            return false;\n"
        "    }\n"
        "    return true;\n"
        "}\n\n"
        "static_assert(DescriptorIdsMatchIndex(),\n"
        '              "descriptor order must match CounterId array order");\n\n'
        "export constexpr const CounterDescriptor &CounterDescriptorFor(\n"
        "    CounterId Id) noexcept\n"
        "{\n"
        "    return CounterDescriptors[static_cast<std::size_t>(Id)];\n"
        "}\n\n"
    )

    for phase in PHASES:
        out.append(
            "export template <typename Top>\n"
            "void FillPerfSignals" + phase.title() + "(const Top &dut, PerfSignals &signals)\n"
            "{\n"
        )
        for signal in signals_for_phase(signals, phase):
            out.append(fill_line(signal))
        out.append("}\n\n")

    out.append("}\n")
    return "".join(out)


def signals_for_phase(signals: list[dict], phase: str) -> list[dict]:
    return [signal for signal in signals if signal["phase"] == phase]


def fill_line(signal: dict) -> str:
    kind, key = signal["source"]
    if kind == "port":
        value = f"static_cast<{signal['type']}>(dut->{key})"
    else:
        value = f"npc::perf::ReadSpecial_{key}(dut)"
    return f"    signals.{signal['name']} = {value};\n"


def write_if_changed(path: Path, content: str) -> bool:
    if path.exists() and path.read_text() == content:
        return False
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(content)
    return True


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--signals", type=Path, required=True)
    parser.add_argument("--counters", type=Path, required=True)
    parser.add_argument("--out-dir", type=Path)
    parser.add_argument(
        "--check",
        action="store_true",
        help="只校验 JSON，不生成 C++（可与 --out-dir 一起用来检查生成物）",
    )
    args = parser.parse_args(argv)

    try:
        signals_document = load_json(args.signals)
        counters_document = load_json(args.counters)
        signals = validate_signals(signals_document, args.signals)
        counters = validate_counters(counters_document, args.counters)
    except ValidationError as error:
        print(f"perf_gen: {error}", file=sys.stderr)
        return 1

    print(f"perf_gen: signals={len(signals)} counters={len(counters)}")
    if not args.check:
        if args.out_dir is None:
            parser.error("--out-dir is required unless --check is used")
        for name, content in (
            ("PerfSignals.ixx", generate_signals(signals)),
            ("PerfTables.ixx", generate_tables(signals, counters)),
        ):
            path = args.out_dir / name
            changed = write_if_changed(path, content)
            print(f"perf_gen: {'wrote' if changed else 'up to date'} {path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
