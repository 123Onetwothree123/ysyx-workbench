#!/usr/bin/env python3

from __future__ import annotations

import argparse
import re
import sys
from dataclasses import dataclass
from pathlib import Path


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
class CppUnit:
    path: Path
    module_name: str | None
    imports: list[tuple[str, int]]
    object_name: str


@dataclass
class BranchState:
    parent_active: bool
    active: bool
    taken: bool


class ScanError(RuntimeError):
    pass


def load_optional_module_defines() -> dict[str, str]:
    manifest = Path(__file__).with_name("optional_modules.mk")
    logical: list[str] = []
    current = ""
    for raw in manifest.read_text().splitlines():
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        if line.endswith("\\"):
            current += line[:-1] + " "
            continue
        current += line
        logical.append(current)
        current = ""
    if current:
        logical.append(current)
    for line in logical:
        match = re.match(r"^OPTIONAL_MODULE_DEFINES\s*:?=\s*(.*)$", line)
        if not match:
            continue
        result: dict[str, str] = {}
        for item in match.group(1).split():
            if "=" not in item:
                raise ScanError(f"optional_modules.mk: 非法项 {item}")
            module_name, macro = item.split("=", 1)
            result[module_name] = macro
        return result
    raise ScanError("optional_modules.mk: 找不到 OPTIONAL_MODULE_DEFINES")


OPTIONAL_MODULE_DEFINES = load_optional_module_defines()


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
    expr = re.sub(r"__has_include\s*\([^)]*\)", "0", expr)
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
    raw_lines = text.splitlines()
    lines: list[tuple[int, str]] = []
    i = 0
    while i < len(raw_lines):
        line_no = i + 1
        line = raw_lines[i]
        while line.endswith("\\") and i + 1 < len(raw_lines):
            line = line[:-1] + raw_lines[i + 1]
            i += 1
        lines.append((line_no, line))
        i += 1
    stack: list[BranchState] = []
    active = True
    for line_no, line in lines:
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


def parse_unit(path: Path, rel: Path, defines: set[str]) -> tuple[str | None, list[tuple[str, int]]]:
    module_name: str | None = None
    imports: list[tuple[str, int]] = []
    for line_no, line in active_lines(path.read_text(errors="replace"), defines, rel):
        if m := MODULE_RE.match(line):
            if module_name is not None:
                raise ScanError(f"{rel}:{line_no}: 一个文件里有多个 module 声明")
            module_name = m.group(1)
        elif m := IMPORT_RE.match(line):
            spec = m.group(1)
            if spec.startswith("<") or spec.startswith('"'):
                continue
            imports.append((spec, line_no))
    return module_name, imports


def scan_sources(
    csrc: Path,
    defines: set[str],
) -> tuple[dict[str, ModuleInfo], list[CppUnit]]:
    ixx_paths: list[Path] = []
    cpp_paths: list[Path] = []
    for path in sorted(csrc.rglob("*")):
        if not path.is_file():
            continue
        if path.suffix == ".ixx":
            ixx_paths.append(path)
        elif path.suffix == ".cpp":
            cpp_paths.append(path)

    modules: dict[str, ModuleInfo] = {}
    for path in ixx_paths:
        rel = path.relative_to(csrc)
        name, imports = parse_unit(path, rel, defines)
        if name is None:
            raise ScanError(f"{rel}: 找不到 module 声明")
        if name in modules:
            raise ScanError(f"{rel}: 模块 {name} 重复声明于 {modules[name].path}")
        optional_macro = OPTIONAL_MODULE_DEFINES.get(name)
        if optional_macro and optional_macro not in defines:
            continue
        modules[name] = ModuleInfo(name, rel, imports)

    units: list[CppUnit] = []
    stems: dict[str, Path] = {}
    for path in cpp_paths:
        rel = path.relative_to(csrc)
        module_name, imports = parse_unit(path, rel, defines)
        if module_name is not None and module_name not in modules:
            optional_macro = OPTIONAL_MODULE_DEFINES.get(module_name)
            if optional_macro and optional_macro not in defines:
                continue
            raise ScanError(f"{rel}: 模块 {module_name} 没有对应的 .ixx")
        if path.stem in stems:
            raise ScanError(f"{rel}: 目标名 {path.stem}.o 与 {stems[path.stem]} 冲突")
        stems[path.stem] = rel
        units.append(CppUnit(rel, module_name, imports, path.stem + ".o"))
    return modules, units


def resolve_import(
    owner: str | None,
    raw: str,
    modules: dict[str, ModuleInfo],
    path: Path,
    line_no: int,
) -> tuple[bool, str | None]:
    if raw == "std" or raw.startswith("std."):
        return True, None
    if raw.startswith(":"):
        if owner is None:
            raise ScanError(f"{path}:{line_no}: 无名模块文件不能使用相对 import {raw}")
        imported = owner.split(":", 1)[0] + raw
    else:
        imported = raw
    if imported not in modules:
        raise ScanError(
            f"{path}:{line_no}: 无法解析模块 {raw}（解析为 {imported}）；"
            "可能缺少源文件或对应功能宏未启用"
        )
    return False, imported


def build_graph(modules: dict[str, ModuleInfo]) -> dict[str, list[str]]:
    graph: dict[str, list[str]] = {}
    for name, info in modules.items():
        deps: list[str] = []
        for raw, line_no in info.imports:
            is_std, imported = resolve_import(name, raw, modules, info.path, line_no)
            if is_std or imported is None or imported == name:
                continue
            if imported not in deps:
                deps.append(imported)
        graph[name] = sorted(deps)
    return graph


def cpp_dependencies(unit: CppUnit, modules: dict[str, ModuleInfo]) -> tuple[list[str], bool]:
    deps: list[str] = []
    uses_std = False
    if unit.module_name is not None:
        deps.append(unit.module_name)
    for raw, line_no in unit.imports:
        is_std, imported = resolve_import(unit.module_name, raw, modules, unit.path, line_no)
        if is_std:
            uses_std = True
            continue
        if imported is None or imported == unit.module_name:
            continue
        if imported not in deps:
            deps.append(imported)
    return sorted(deps), uses_std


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
    cpp_units: list[CppUnit],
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
    lines.append("NPC_IXX_OBJS := \\")
    for i, name in enumerate(order):
        suffix = " \\" if i + 1 < len(order) else ""
        lines.append(f"  {module_object_name(modules[name])}{suffix}")
    lines.append("")
    lines.append("NPC_IXX_PCMS := \\")
    for i, name in enumerate(order):
        suffix = " \\" if i + 1 < len(order) else ""
        lines.append(f"  {module_pcm_path(name)}{suffix}")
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
    lines.append("")
    for unit in cpp_units:
        deps, uses_std = cpp_dependencies(unit, modules)
        if compiler == "gcc":
            dep_names = [module_object_name(modules[dep]) for dep in deps]
            if uses_std:
                dep_names.append("$(STD_MODULE_OBJ)")
        else:
            dep_names = [module_pcm_path(dep) for dep in deps]
            if uses_std:
                dep_names.append("$(NPC_PCM_DIR)/std.pcm")
        if dep_names:
            lines.append(f"{unit.object_name}: {' '.join(dep_names)}")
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
        modules, cpp_units = scan_sources(csrc, defines)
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
        print(make_fragment(modules, graph, order, cpp_units, args.compiler, csrc, args.make_prefix))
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
