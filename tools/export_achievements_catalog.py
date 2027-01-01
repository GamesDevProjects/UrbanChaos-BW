#!/usr/bin/env python3
"""Export OpenChaos achievements catalog from C++ source to BWLauncher JSON.

Parses `new_game/src/achievements/achievements_catalog.cpp` (`kCatalog[]`) and
emits deterministic pretty-printed UTF-8 JSON at
`bw_launcher/achievements_catalog.json` containing English-only source strings
(zero bundled translations).

Usage:
    python tools/export_achievements_catalog.py          # generate/update JSON
    python tools/export_achievements_catalog.py --check  # verify exact parity
"""

from __future__ import annotations

import argparse
import difflib
import json
import re
import sys
from pathlib import Path
from typing import Any, Optional

REPO_ROOT = Path(__file__).resolve().parent.parent
DEFAULT_CPP = REPO_ROOT / "new_game" / "src" / "achievements" / "achievements_catalog.cpp"
DEFAULT_HEADER = REPO_ROOT / "new_game" / "src" / "achievements" / "achievements_catalog.h"
DEFAULT_OUT = REPO_ROOT / "bw_launcher" / "achievements_catalog.json"

SCHEMA_VERSION = 1
EXPECTED_FIELD_COUNT = 9

CATEGORY_MAP = {
    "AchievementCategory::General": "general",
    "AchievementCategory::Missions": "missions",
}


def strip_cpp_comments(source: str) -> str:
    """Remove // and /* */ comments while preserving string and char literals."""
    out: list[str] = []
    i = 0
    n = len(source)
    while i < n:
        ch = source[i]
        if ch in ('"', "'"):
            quote = ch
            out.append(ch)
            i += 1
            while i < n:
                c = source[i]
                out.append(c)
                if c == "\\" and i + 1 < n:
                    out.append(source[i + 1])
                    i += 2
                    continue
                i += 1
                if c == quote:
                    break
        elif ch == "/" and i + 1 < n and source[i + 1] == "/":
            i += 2
            while i < n and source[i] != "\n":
                i += 1
        elif ch == "/" and i + 1 < n and source[i + 1] == "*":
            i += 2
            while i + 1 < n and not (source[i] == "*" and source[i + 1] == "/"):
                if source[i] == "\n":
                    out.append("\n")
                i += 1
            i += 2
        else:
            out.append(ch)
            i += 1
    return "".join(out)


def find_matching_brace(text: str, open_pos: int) -> int:
    """Return index of '}' matching '{' at open_pos, ignoring string literals."""
    assert text[open_pos] == "{"
    depth = 0
    i = open_pos
    n = len(text)
    while i < n:
        ch = text[i]
        if ch in ('"', "'"):
            quote = ch
            i += 1
            while i < n:
                if text[i] == "\\" and i + 1 < n:
                    i += 2
                    continue
                if text[i] == quote:
                    i += 1
                    break
                i += 1
            continue
        if ch == "{":
            depth += 1
        elif ch == "}":
            depth -= 1
            if depth == 0:
                return i
        i += 1
    raise ValueError("Unclosed '{' while parsing kCatalog initializer")


def split_top_level_commas(body: str) -> list[str]:
    """Split a C++ initializer body on top-level commas (outside quotes/braces)."""
    parts: list[str] = []
    start = 0
    depth = 0
    i = 0
    n = len(body)
    while i < n:
        ch = body[i]
        if ch in ('"', "'"):
            quote = ch
            i += 1
            while i < n:
                if body[i] == "\\" and i + 1 < n:
                    i += 2
                    continue
                if body[i] == quote:
                    i += 1
                    break
                i += 1
            continue
        if ch in ("{", "(", "["):
            depth += 1
        elif ch in ("}", ")", "]"):
            depth -= 1
        elif ch == "," and depth == 0:
            item = body[start:i].strip()
            if item:
                parts.append(item)
            start = i + 1
        i += 1
    tail = body[start:].strip()
    if tail:
        parts.append(tail)
    return parts


def decode_cpp_string(expr: str) -> str:
    """Decode one or more adjacent C++ double-quoted string literals."""
    i = 0
    n = len(expr)
    out: list[str] = []
    saw_literal = False

    while i < n:
        while i < n and expr[i].isspace():
            i += 1
        if i >= n:
            break
        if expr[i] != '"':
            raise ValueError(f"Expected C++ string literal, got: {expr!r}")
        saw_literal = True
        i += 1
        while i < n and expr[i] != '"':
            c = expr[i]
            if c == "\\":
                if i + 1 >= n:
                    raise ValueError(f"Trailing backslash in string literal: {expr!r}")
                esc = expr[i + 1]
                if esc == "n":
                    out.append("\n")
                    i += 2
                elif esc == "r":
                    out.append("\r")
                    i += 2
                elif esc == "t":
                    out.append("\t")
                    i += 2
                elif esc in ('\\', '"', "'"):
                    out.append(esc)
                    i += 2
                elif esc == "x":
                    m = re.match(r"[0-9a-fA-F]{1,2}", expr[i + 2 :])
                    if not m:
                        raise ValueError(f"Invalid \\x escape in string literal: {expr!r}")
                    out.append(chr(int(m.group(0), 16)))
                    i += 2 + len(m.group(0))
                else:
                    raise ValueError(f"Unsupported escape \\{esc} in string literal: {expr!r}")
            else:
                out.append(c)
                i += 1
        if i >= n or expr[i] != '"':
            raise ValueError(f"Unterminated string literal: {expr!r}")
        i += 1

    if not saw_literal:
        raise ValueError(f"Empty string literal expression: {expr!r}")
    return "".join(out)


def parse_nullable_string(expr: str) -> Optional[str]:
    cleaned = expr.strip()
    if cleaned in ("nullptr", "NULL", "0"):
        return None
    return decode_cpp_string(cleaned)


def parse_bool(expr: str) -> bool:
    cleaned = expr.strip()
    if cleaned == "true":
        return True
    if cleaned == "false":
        return False
    raise ValueError(f"Expected boolean literal ('true'/'false'), got: {expr!r}")


def parse_int(expr: str) -> int:
    cleaned = expr.strip().rstrip("uUlL")
    return int(cleaned, 0)


def read_expected_count(header_path: Path) -> Optional[int]:
    if not header_path.is_file():
        return None
    text = strip_cpp_comments(header_path.read_text(encoding="utf-8"))
    m = re.search(r"\bACHIEVEMENT_COUNT\s*=\s*(\d+)\s*;", text)
    return int(m.group(1)) if m else None


def parse_catalog_cpp(cpp_path: Path, header_path: Optional[Path] = None) -> dict[str, Any]:
    raw = cpp_path.read_text(encoding="utf-8")
    clean = strip_cpp_comments(raw)

    m = re.search(r"\bkCatalog\s*\[[^\]]*\]\s*=\s*\{", clean)
    if not m:
        raise ValueError(f"Could not locate kCatalog[] initializer in {cpp_path}")

    open_brace = m.end() - 1
    close_brace = find_matching_brace(clean, open_brace)
    array_body = clean[open_brace + 1 : close_brace]

    raw_entries = split_top_level_commas(array_body)
    achievements: list[dict[str, Any]] = []
    seen_ids: set[str] = set()
    seen_icons: set[int] = set()

    for idx, entry_text in enumerate(raw_entries):
        s = entry_text.strip()
        if not (s.startswith("{") and s.endswith("}")):
            raise ValueError(f"Catalog entry #{idx} is not brace-enclosed: {s!r}")

        fields = split_top_level_commas(s[1:-1])
        if len(fields) != EXPECTED_FIELD_COUNT:
            raise ValueError(
                f"Catalog entry #{idx} has {len(fields)} fields, expected {EXPECTED_FIELD_COUNT}: {s!r}"
            )

        api_name = decode_cpp_string(fields[0])
        if not api_name or not api_name.isascii():
            raise ValueError(f"Catalog entry #{idx} has invalid api_name: {api_name!r}")
        if api_name in seen_ids:
            raise ValueError(f"Duplicate achievement id: {api_name!r}")
        seen_ids.add(api_name)

        cat_token = fields[1].strip()
        if cat_token not in CATEGORY_MAP:
            raise ValueError(f"Catalog entry '{api_name}' has unknown category: {cat_token!r}")
        category = CATEGORY_MAP[cat_token]

        mission_leaf = parse_nullable_string(fields[2])
        mission_label = parse_nullable_string(fields[3])
        title_en = decode_cpp_string(fields[4])
        hint_en = decode_cpp_string(fields[5])
        progress_max = parse_int(fields[6])
        _campaign_only = parse_bool(fields[7])
        icon_index = parse_int(fields[8])

        if not title_en or not hint_en:
            raise ValueError(f"Catalog entry '{api_name}' has empty title_en or hint_en")
        if progress_max < 1:
            raise ValueError(f"Catalog entry '{api_name}' has invalid progress_max: {progress_max}")
        if icon_index < 0 or icon_index in seen_icons:
            raise ValueError(f"Catalog entry '{api_name}' has invalid/duplicate icon_index: {icon_index}")
        seen_icons.add(icon_index)

        for field_name, val in (
            ("mission_leaf", mission_leaf),
            ("mission_label", mission_label),
            ("title_en", title_en),
            ("hint_en", hint_en),
        ):
            if val is not None and not val.isascii():
                raise ValueError(
                    f"Catalog entry '{api_name}' field '{field_name}' contains non-ASCII text: {val!r}"
                )

        achievements.append(
            {
                "id": api_name,
                "category": category,
                "mission_leaf": mission_leaf,
                "mission_label": mission_label,
                "title_en": title_en,
                "hint_en": hint_en,
                "progress_max": progress_max,
                "icon_index": icon_index,
            }
        )

    expected_count = read_expected_count(header_path) if header_path else None
    if expected_count is not None and len(achievements) != expected_count:
        raise ValueError(
            f"Parsed {len(achievements)} catalog entries, but ACHIEVEMENT_COUNT in {header_path} is {expected_count}"
        )

    return {
        "schema_version": SCHEMA_VERSION,
        "achievements": achievements,
    }


def serialize_catalog(catalog: dict[str, Any]) -> str:
    return json.dumps(catalog, indent=2, ensure_ascii=False) + "\n"


def main(argv: Optional[list[str]] = None) -> int:
    parser = argparse.ArgumentParser(
        description="Export OpenChaos achievements_catalog.cpp to bw_launcher/achievements_catalog.json.",
    )
    parser.add_argument(
        "--cpp",
        type=Path,
        default=DEFAULT_CPP,
        help=f"Path to achievements_catalog.cpp (default: {DEFAULT_CPP})",
    )
    parser.add_argument(
        "--header",
        type=Path,
        default=DEFAULT_HEADER,
        help=f"Path to achievements_catalog.h for count check (default: {DEFAULT_HEADER})",
    )
    parser.add_argument(
        "--out",
        type=Path,
        default=DEFAULT_OUT,
        help=f"Output JSON path (default: {DEFAULT_OUT})",
    )
    parser.add_argument(
        "--check",
        action="store_true",
        help="Verify that the existing JSON matches achievements_catalog.cpp without writing.",
    )
    args = parser.parse_args(argv)

    try:
        catalog = parse_catalog_cpp(args.cpp, args.header)
    except Exception as exc:
        print(f"[FAIL] Could not parse {args.cpp}: {exc}", file=sys.stderr)
        return 1

    expected_text = serialize_catalog(catalog)
    count = len(catalog["achievements"])

    if args.check:
        if not args.out.is_file():
            print(
                f"[FAIL] Achievements catalog JSON is missing: {args.out}\n"
                f"  Run: python tools/export_achievements_catalog.py",
                file=sys.stderr,
            )
            return 1
        actual_text = args.out.read_text(encoding="utf-8").replace("\r\n", "\n")
        if actual_text != expected_text:
            print(
                f"[FAIL] Achievements catalog mismatch: {args.out} is out of sync with {args.cpp}",
                file=sys.stderr,
            )
            diff = list(
                difflib.unified_diff(
                    actual_text.splitlines(keepends=True),
                    expected_text.splitlines(keepends=True),
                    fromfile=str(args.out),
                    tofile="expected (from achievements_catalog.cpp)",
                    n=2,
                )
            )
            for line in diff[:80]:
                sys.stderr.write(line)
            if len(diff) > 80:
                print(f"... ({len(diff) - 80} more diff lines truncated)", file=sys.stderr)
            print(
                "\nRegenerate with: python tools/export_achievements_catalog.py",
                file=sys.stderr,
            )
            return 1
        print(f"[OK] Achievements catalog matches achievements_catalog.cpp ({count} entries): {args.out}")
        return 0

    args.out.parent.mkdir(parents=True, exist_ok=True)
    with args.out.open("w", encoding="utf-8", newline="\n") as f:
        f.write(expected_text)
    print(f"[OK] Exported {count} achievements to {args.out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
