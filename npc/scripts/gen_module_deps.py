#!/usr/bin/env python3

from __future__ import annotations

import argparse
import re
import sys
from dataclasses import dataclass
from pathlib import Path


OPTIONAL_MODULE_DEFINES: dict[str, str] = {
    "npc.PerfSignals": "NPC_ENABLE_PERF",
    "npc.PerfTypes": "NPC_ENABLE_PERF",
    "npc.PerfTables": "NPC_ENABLE_PERF",
    "npc.DicArchCounterStats": "NPC_ENABLE_PERF",
    "npc.PerfCounterDescriptors": "NPC_ENABLE_PERF",
    "npc.PerfCounterAccumulator": "NPC_ENABLE_PERF",
}

MODULE_RE = re.compile(
    r"^\s*(?:export\s+)?module\s+"
    r"([A-Za-z_]\w*(?:\.[A-Za-z_]\w*)*(?::[A-Za-z_]\w*)?)\s*;"
)
IMPORT_RE = re.compile(
    r"^\s*(?:export\s+)?import\s*"
    r"(<[^>]+>|:[A-Za-z_]\w*|\"[^\"]+\"|"
    r"[A-Za-z_]\w*(?:\.[A-Za-z_]\w*)*(?::[A-Za-z_]\w*)?)\s*;"
)
DIRECTIVE_RE = re.compile(r"^\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)$")


@dataclass
class ModuleInfo:
    name: str
    path: Path
    imports: list[tuple[str, int]]


@dataclass
class BranchState:
    parent_active: bool
    active: bool
    taken: bool


class ScanError(RuntimeError):
    pass


def strip_comments(text: str) -> str:
    result: list[str] = []
    i = 0
    n = len(text)
    block = False
    while i < n:
        c = text[i]
        nxt = text[i + 1] if i + 1 < n else ""
        if block:
            if c == "*" and nxt == "/":
                result.append("  ")
                i += 2
                block = False
            elif c == "\n":
                result.append("\n")
                i += 1
            else:
                result.append(" ")
                i += 1
            continue
        if c == "/" and nxt == "/":
            i += 2
            while i < n and text[i] != "\n":
                result.append(" ")
                i += 1
            continue
        if c == "/" and nxt == "*":
            result.append("  ")
            i += 2
            block = True
            continue
        if c in ('"', "'"):
            quote = c
            result.append(c)
            i += 1
            while i < n:
                ch = text[i]
                result.append(ch)
                i += 1
                if ch == "\\" and i < n:
                    result.append(text[i])
                    i += 1
                elif ch == quote:
                    break
            continue
        result.append(c)
        i += 1
    return "".join(result)


def eval_if_expression(expr: str, defines: set[str], path: Path, line_no: int) -> bool:
    expr = re.sub(
        r"\bdefined\s*\(\s*([A-Za-z_]\w*)\s*\)|\bdefined\s+([A-Za-z_]\w*)",
        lambda m: "1" if (m.group(1) or m.group(2)) in defines else "0",
        expr,
    )
    expr = re.sub(
        r"\b[A-Za-z_]\w*\b",
        lambda m: "1" if m.group(0) in defines else "0",
        expr,
    )
    if not re.fullmatch(r"[\s01()!&|]+", expr):
        raise ScanError(f"{path}:{line_no}: 不支持的 #if 表达式: {expr.strip()}")
    expr = expr.replace("&&", " and ").replace("||", " or ").replace("!", " not ")
    try:
        return bool(eval(expr, {"__builtins__": {}}, {}))
    except Exception as exc:
        raise ScanError(f"{path}:{line_no}: 无法求值 #if 表达式: {expr.strip()}") from exc


def active_lines(text: str, defines: set[str], path: Path):
    text = strip_comments(text)
    stack: list[BranchState] = []
    active = True
    for line_no, line in enumerate(text.splitlines(), 1):
        m = DIRECTIVE_RE.match(line)
        if m:
            directive, rest = m.group(1), m.group(2).strip()
            if directive in ("ifdef", "ifndef", "if"):
                if directive == "ifdef":
                    cond = rest in defines
                elif directive == "ifndef":
                    cond = rest not in defines
                else:
                    cond = eval_if_expression(rest, defines, path, line_no)
                parent = active
                stack.append(BranchState(parent, parent and cond, cond))
                active = parent and cond
            elif directive == "elif":
                if not stack:
                    raise ScanError(f"{path}:{line_no}: 孤立的 #elif")
                top = stack[-1]
                if not top.parent_active or top.taken:
                    top.active = False
                else:
                    cond = eval_if_expression(rest, defines, path, line_no)
                    top.active = cond
                    top.taken = cond
                active = top.active
            elif directive == "else":
                if not stack:
                    raise ScanError(f"{path}:{line_no}: 孤立的 #else")
                top = stack[-1]
                top.active = top.parent_active and not top.taken
                top.taken = True
                active = top.active
            elif directive == "endif":
                if not stack:
                    raise ScanError(f"{path}:{line_no}: 孤立的 #endif")
                stack.pop()
                active = stack[-1].active if stack else True
            continue
        if active:
            yield line_no, line
    if stack:
        raise ScanError(f"{path}: 条件编译块没有闭合")


def scan_modules(csrc: Path, defines: set[str]) -> dict[str, ModuleInfo]:
    modules: dict[str, ModuleInfo] = {}
    for path in sorted(csrc.rglob("*.ixx")):
        rel = path.relative_to(csrc)
        name: str | None = None
        imports: list[tuple[str, int]] = []
        for line_no, line in active_lines(path.read_text(errors="replace"), defines, rel):
            if m := MODULE_RE.match(line):
                if name is not None:
                    raise ScanError(f"{rel}:{line_no}: 一个文件里有多个 module 声明")
                name = m.group(1)
            elif m := IMPORT_RE.match(line):
                spec = m.group(1)
                if spec.startswith("<") or spec.startswith('"'):
                    continue
                imports.append((spec, line_no))
        if name is None:
            raise ScanError(f"{rel}: 找不到 module 声明")
        if name in modules:
            raise ScanError(f"{rel}: 模块 {name} 重复声明于 {modules[name].path}")
        optional_macro = OPTIONAL_MODULE_DEFINES.get(name)
        if optional_macro and optional_macro not in defines:
            continue
        modules[name] = ModuleInfo(name, rel, imports)
    return modules


def build_graph(modules: dict[str, ModuleInfo]) -> dict[str, list[str]]:
    graph: dict[str, list[str]] = {}
    for name, info in modules.items():
        deps: list[str] = []
        for raw, line_no in info.imports:
            if raw == "std" or raw.startswith("std."):
                continue
            if raw.startswith(":"):
                primary = name.split(":", 1)[0]
                imported = primary + raw
            else:
                imported = raw
            if imported == name:
                continue
            if imported not in modules:
                raise ScanError(
                    f"{info.path}:{line_no}: 无法解析模块 {raw}（解析为 {imported}）；"
                    "可能缺少源文件或对应功能宏未启用"
                )
            if imported not in deps:
                deps.append(imported)
        graph[name] = sorted(deps)
    return graph


def topological_order(graph: dict[str, list[str]]) -> list[str]:
    order: list[str] = []
    state: dict[str, int] = {}
    stack: list[str] = []

    def visit(name: str) -> None:
        s = state.get(name, 0)
        if s == 2:
            return
        if s == 1:
            start = stack.index(name)
            cycle = " -> ".join(stack[start:] + [name])
            raise ScanError(f"模块依赖存在环: {cycle}")
        state[name] = 1
        stack.append(name)
        for dep in graph[name]:
            visit(dep)
        stack.pop()
        state[name] = 2
        order.append(name)

    for name in sorted(graph):
        visit(name)
    return order


def make_path(path: Path, csrc: Path, absolute: bool, prefix: str) -> str:
    if absolute:
        return str(path.resolve())
    rel = path.relative_to(csrc).as_posix()
    if prefix == "":
        return rel
    return f"{prefix}/{rel}"


def imports_std(info: ModuleInfo) -> bool:
    return any(raw == "std" or raw.startswith("std.") for raw, _ in info.imports)


def module_object_name(info: ModuleInfo) -> str:
    return info.path.as_posix().replace("/", "__") + ".o"


def module_pcm_path(name: str) -> str:
    return f"$(NPC_PCM_DIR)/{name.replace(':', '-')}.pcm"


def make_fragment(
    modules: dict[str, ModuleInfo],
    graph: dict[str, list[str]],
    order: list[str],
    compiler: str,
    csrc: Path,
    make_prefix: str,
) -> str:
    lines = ["NPC_IXX_SRCS := \\"]
    for i, name in enumerate(order):
        info = modules[name]
        suffix = " \\" if i + 1 < len(order) else ""
        lines.append(f"  {make_path(csrc / info.path, csrc, False, make_prefix)}{suffix}")
    lines.append("")
    for name in order:
        info = modules[name]
        if compiler == "gcc":
            deps = [module_object_name(modules[dep]) for dep in graph[name]]
            if imports_std(info):
                deps.append("$(STD_MODULE_OBJ)")
            if deps:
                lines.append(f"{module_object_name(info)}: {' '.join(deps)}")
        else:
            deps = [module_pcm_path(dep) for dep in graph[name]]
            if imports_std(info):
                deps.append("$(NPC_PCM_DIR)/std.pcm")
            if deps:
                lines.append(f"{module_pcm_path(name)}: {' '.join(deps)}")
    return "\n".join(lines)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--csrc", type=Path, default=Path("npc/csrc"), help="csrc 根目录")
    parser.add_argument("--format", choices=("summary", "order", "make"), default="summary")
    parser.add_argument("--compiler", choices=("gcc", "clang"), default="gcc")
    parser.add_argument("--define", "-D", action="append", default=[], help="启用的编译宏，可重复")
    parser.add_argument("--exclude-module", action="append", default=[], help="额外排除的模块名，可重复")
    parser.add_argument("--absolute", action="store_true", help="order 输出绝对路径")
    parser.add_argument("--make-prefix", default="$(NPC_CSRC_DIR)", help="make 格式中的路径前缀")
    args = parser.parse_args()

    csrc = args.csrc.resolve()
    if not csrc.is_dir():
        print(f"错误：csrc 目录不存在: {csrc}", file=sys.stderr)
        return 1

    defines = {x.split("=", 1)[0] for x in args.define}
    try:
        modules = scan_modules(csrc, defines)
        for mod in args.exclude_module:
            modules.pop(mod, None)
            for info in modules.values():
                info.imports = [(raw, line) for raw, line in info.imports if raw != mod]
        graph = build_graph(modules)
        order = topological_order(graph)
    except ScanError as exc:
        print(f"错误：{exc}", file=sys.stderr)
        return 1

    if args.format == "order":
        for name in order:
            info = modules[name]
            print(make_path(csrc / info.path, csrc, args.absolute, ""))
        return 0

    if args.format == "make":
        print(make_fragment(modules, graph, order, args.compiler, csrc, args.make_prefix))
        return 0

    edge_count = sum(len(v) for v in graph.values())
    print(f"modules: {len(modules)}")
    print(f"dependency edges: {edge_count}")
    print(f"defines: {', '.join(sorted(defines)) if defines else '(none)'}")
    print("topological order (dependencies first):")
    for i, name in enumerate(order, 1):
        info = modules[name]
        deps = ", ".join(graph[name]) if graph[name] else "-"
        print(f"  {i:2d}. {info.path} -> {deps}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
