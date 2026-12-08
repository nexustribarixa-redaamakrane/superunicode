#!/usr/bin/env python3
"""
Generate sucs_ucd_names.h and sucs_ucd_names.c from UnicodeData.txt plus the
compiled SUVMP mutation manifest.

Usage: python gen_ucd_names.py [path_to_UnicodeData.txt] [unicode_version]
       If the path is omitted, downloads from unicode.org.
       unicode_version defaults to SUCD_UNICODE_VERSION ("MAJOR.MINOR") and
       is written into the generated banners; it must be kept in sync with
       SUCS_UNICODE_VERSION_MAJOR/MINOR in sucs_compat.h.

The mutation manifest (Public/0.1.0/sucd/SUVMutations.txt) is the single
source of truth for renames, deletions, merges, and relocations. It is
compiled from the pinned Unicode 18.0 sources by tools/gen_suvmp.py.
"""

import argparse
import os
import re
import sys
import urllib.request

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
PROJECT_ROOT = os.path.dirname(SCRIPT_DIR)
INCLUDE_DIR = os.path.join(PROJECT_ROOT, "include", "superunicode")
SRC_DIR = os.path.join(PROJECT_ROOT, "src")
MANIFEST_PATH = os.path.join(
    PROJECT_ROOT, "Public", "0.1.0", "sucd", "SUVMutations.txt"
)

# Unicode release the UCS/UCB name database is generated from.
SUCD_UNICODE_VERSION = "18.0"


def detect_version(path, fallback):
    """Recover the Unicode version from a versioned UCD path (…/18.0.0/…)."""
    match = re.search(r"(\d+)\.(\d+)\.(\d+)", str(path).replace("\\", "/"))
    if match:
        return f"{match.group(1)}.{match.group(2)}"
    return fallback


def load_manifest(path=MANIFEST_PATH):
    """Return (renames, removed) from the compiled SUVMP manifest."""
    renames = {}
    removed = set()
    with open(path, "r", encoding="utf-8", newline=None) as handle:
        for raw in handle:
            line = raw.strip()
            if not line or line.startswith("#"):
                continue
            fields = line.split(";")
            if len(fields) != 8:
                raise ValueError(f"bad manifest row in {path}: {line!r}")
            action, _reason, _version, source, _target, name, _ucd, _origin = fields
            cp = int(source, 16)
            if action == "RENAME":
                renames[cp] = name
            elif action in ("DELETE", "MERGE", "RELOCATE"):
                removed.add(cp)
            else:
                raise ValueError(f"unknown manifest action {action!r}")
    return renames, removed


def fetch_udata(path=None, version=SUCD_UNICODE_VERSION):
    if path and os.path.isfile(path):
        return path
    url = f"https://www.unicode.org/Public/{version}/ucd/UnicodeData.txt"
    dest = os.path.join(os.environ.get("TEMP", "."), "UnicodeData.txt")
    print(f"Downloading {url} ...")
    urllib.request.urlretrieve(url, dest)
    return dest


def parse_udata(path, manifest, version=SUCD_UNICODE_VERSION):
    renames, removed = manifest
    entries = []
    with open(path, "r", encoding="utf-8", newline=None) as handle:
        for raw in handle:
            line = raw.strip()
            if not line or line.startswith("#"):
                continue
            parts = line.split(";")
            if len(parts) < 2:
                continue
            cp = int(parts[0], 16)
            name = parts[1].strip()
            if name.startswith("<") and name.endswith(">"):
                continue
            if name == "<control>" or not name:
                continue
            if cp in removed:
                continue
            name = renames.get(cp, name)
            entries.append((cp, name))
    entries.sort(key=lambda item: item[0])
    return entries


def build_pool_and_index(entries):
    pool = bytearray()
    index = []
    for cp, name in entries:
        offset = len(pool)
        name_bytes = name.encode("ascii")
        pool.extend(name_bytes)
        index.append((cp, offset, len(name_bytes)))
    return bytes(pool), index


def header_text(count, version):
    lines = [
        "#ifndef SUPERUNICODE_SUCS_UCD_NAMES_H",
        "#define SUPERUNICODE_SUCS_UCD_NAMES_H",
        "",
        '#include "sucs_types.h"',
        '#include "sucs_compat.h"',
        "",
        "#ifdef __cplusplus",
        'extern "C" {',
        "#endif",
        "",
        "/* ========================================================================",
        f" * Unicode Character Database Name Lookup (Unicode {version})",
        " *",
        " * Names carry the SUVMP 0.1.0 effective rectifications (renames,",
        " * deletions, the U+212B relocation, and canonical-duplicate merges)",
        " * compiled into Public/0.1.0/sucd/SUVMutations.txt by",
        " * tools/gen_suvmp.py from the pinned Unicode 18.0 inputs; this is the",
        " * effective SuperUnicode 0.1.0 database, not raw UCD parity.",
        " *",
        " * Provides codepoint -> character name resolution for all named",
        " * codepoints in the Unicode Compatibility Range (0x000000 - 0x10FFFF).",
        " * Data is stored in a packed string pool with a sorted index table",
        " * for O(log n) binary search lookup.",
        " * ======================================================================== */",
        "",
        "/* Total named codepoints in database */",
        f"#define SUCS_UCD_NAME_COUNT {count}",
        "",
        "/* Index entry: codepoint -> name pool offset */",
        "typedef struct {",
        "    uint32_t cp;           /* Unicode codepoint */",
        "    uint32_t name_offset;  /* Byte offset into sucs_ucd_name_pool[] */",
        "    uint16_t name_length;  /* Length of name string in bytes */",
        "} sucs_ucd_name_entry_t;",
        "",
        "/* Sorted index table (binary-searchable by codepoint) */",
        "extern const sucs_ucd_name_entry_t sucs_ucd_name_index[SUCS_UCD_NAME_COUNT];",
        "",
        "/* Packed string pool containing all character names */",
        "extern const char sucs_ucd_name_pool[];",
        "",
        "/* ========================================================================",
        " * Lookup API",
        " * ======================================================================== */",
        "",
        "/**",
        " * Returns the Unicode character name for a given codepoint.",
        " * Returns NULL if the codepoint has no name in the UCD.",
        " * Uses O(log n) binary search on the sorted index table.",
        " */",
        "const char* sucs_ucd_get_name(sucs_char_t cp);",
        "",
        "/**",
        " * Returns the length of the Unicode character name for a given codepoint.",
        " * Returns 0 if the codepoint has no name in the UCD.",
        " */",
        "uint16_t sucs_ucd_name_length(sucs_char_t cp);",
        "",
        "/**",
        " * Copies the Unicode character name for a given codepoint into out_buf.",
        " * Returns the number of bytes copied, or 0 if not found or buffer too small.",
        " */",
        "uint16_t sucs_ucd_get_name_copy(sucs_char_t cp, char* out_buf, uint16_t buf_size);",
        "",
        "#ifdef __cplusplus",
        "}",
        "#endif",
        "",
        "#endif /* SUPERUNICODE_SUCS_UCD_NAMES_H */",
    ]
    return "\n".join(lines) + "\n"


def source_text(pool, index, version):
    lines = [
        '#include "superunicode/sucs_ucd_names.h"',
        "#include <stdint.h>",
        "#include <stdbool.h>",
        "",
        "/* ========================================================================",
        f" * Auto-generated Unicode {version} Character Name Database",
        " * SUVMP 0.1.0 rectifications applied from the compiled manifest",
        " * Public/0.1.0/sucd/SUVMutations.txt (see tools/gen_suvmp.py);",
        " * this is the effective SuperUnicode 0.1.0 name database.",
        f" * Source: https://www.unicode.org/Public/{version}.0/ucd/UnicodeData.txt",
        f" * Entries: {len(index)} named codepoints",
        f" * Pool size: {len(pool)} bytes",
        " * ======================================================================== */",
        "",
        "const char sucs_ucd_name_pool[] = {",
    ]
    for i in range(0, len(pool), 16):
        chunk = pool[i : i + 16]
        lines.append("    " + ", ".join(f"0x{byte:02x}" for byte in chunk) + ",")
    lines.extend(
        [
            "};",
            "",
            "const sucs_ucd_name_entry_t sucs_ucd_name_index[SUCS_UCD_NAME_COUNT] = {",
        ]
    )
    for cp, offset, length in index:
        lines.append(f"    {{ 0x{cp:08x}u, {offset:7d}u, {length:3d} }},")
    lines.extend(
        [
            "};",
            "",
            "static int sucs_ucd_name_bsearch(sucs_char_t cp) {",
            "    int lo = 0;",
            "    int hi = SUCS_UCD_NAME_COUNT - 1;",
            "    while (lo <= hi) {",
            "        int mid = lo + (hi - lo) / 2;",
            "        uint32_t mid_cp = sucs_ucd_name_index[mid].cp;",
            "        if (cp < mid_cp) {",
            "            hi = mid - 1;",
            "        } else if (cp > mid_cp) {",
            "            lo = mid + 1;",
            "        } else {",
            "            return mid;",
            "        }",
            "    }",
            "    return -1;",
            "}",
            "",
            "const char* sucs_ucd_get_name(sucs_char_t cp) {",
            "    int idx = sucs_ucd_name_bsearch(cp);",
            "    if (idx < 0) return (const char*)0;",
            "    return &sucs_ucd_name_pool[sucs_ucd_name_index[idx].name_offset];",
            "}",
            "",
            "uint16_t sucs_ucd_name_length(sucs_char_t cp) {",
            "    int idx = sucs_ucd_name_bsearch(cp);",
            "    if (idx < 0) return 0;",
            "    return sucs_ucd_name_index[idx].name_length;",
            "}",
            "",
            "uint16_t sucs_ucd_get_name_copy(sucs_char_t cp, char* out_buf, uint16_t buf_size) {",
            "    int idx = sucs_ucd_name_bsearch(cp);",
            "    if (idx < 0) return 0;",
            "    uint16_t len = sucs_ucd_name_index[idx].name_length;",
            "    if (len >= buf_size) return 0;",
            "    const char* src = &sucs_ucd_name_pool[sucs_ucd_name_index[idx].name_offset];",
            "    for (uint16_t i = 0; i < len; i++) {",
            "        out_buf[i] = src[i];",
            "    }",
            "    out_buf[len] = '\\0';",
            "    return len;",
            "}",
        ]
    )
    return "\n".join(lines) + "\n"


def write_text(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as handle:
        handle.write(text)


def read_text(path):
    with open(path, "r", encoding="utf-8", newline=None) as handle:
        return handle.read()


def generate_texts(udata_path, version, manifest_path=MANIFEST_PATH):
    manifest = load_manifest(manifest_path)
    entries = parse_udata(udata_path, manifest, version)
    pool, index = build_pool_and_index(entries)
    return header_text(len(index), version), source_text(pool, index, version), len(index)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("udata_path", nargs="?", help="path to UnicodeData.txt")
    parser.add_argument("version", nargs="?", help="Unicode MAJOR.MINOR version")
    parser.add_argument("--manifest", default=MANIFEST_PATH, help="SUVMP manifest path")
    parser.add_argument(
        "--check", action="store_true", help="verify generated files instead of writing"
    )
    args = parser.parse_args(argv)

    version = args.version or detect_version(args.udata_path, SUCD_UNICODE_VERSION)
    path = fetch_udata(args.udata_path, version)
    print(f"Parsing {path} (Unicode {version}) ...")
    header, source, count = generate_texts(path, version, args.manifest)
    print(f"Found {count} named codepoints")

    header_path = os.path.join(INCLUDE_DIR, "sucs_ucd_names.h")
    source_path = os.path.join(SRC_DIR, "sucs_ucd_names.c")

    if args.check:
        ok = True
        for target, expected in ((header_path, header), (source_path, source)):
            actual = read_text(target) if os.path.isfile(target) else ""
            if actual != expected:
                print(f"DRIFT: {target}")
                ok = False
        if ok:
            print("Name database matches the compiled manifest.")
        return 0 if ok else 1

    print(f"Writing {header_path} ...")
    write_text(header_path, header)
    print(f"Writing {source_path} ...")
    write_text(source_path, source)
    print("Done.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
