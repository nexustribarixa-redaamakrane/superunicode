#!/usr/bin/env python3
"""
Generate sucs_ucd_names.h and sucs_ucd_names.c from UnicodeData.txt.

Usage: python gen_ucd_names.py [path_to_UnicodeData.txt] [unicode_version]
       If the path is omitted, downloads from unicode.org.
       unicode_version defaults to SUCD_UNICODE_VERSION ("MAJOR.MINOR") and
       is written into the generated banners; it must be kept in sync with
       SUCS_UNICODE_VERSION_MAJOR/MINOR in sucs_compat.h.
"""

import sys, os, re, urllib.request, struct

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
PROJECT_ROOT = os.path.dirname(SCRIPT_DIR)
INCLUDE_DIR = os.path.join(PROJECT_ROOT, "include", "superunicode")
SRC_DIR = os.path.join(PROJECT_ROOT, "src")

# Unicode release the UCS/UCB name database is generated from.
SUCD_UNICODE_VERSION = "18.0"

# SuperUnicode Versioned Mutability Policy (SUVMP) 0.1.0 rectifications,
# applied to the Unicode 18.0 baseline so the generated database carries the
# EFFECTIVE SuperUnicode 0.1.0 names (the same rectifications recorded as
# rules in src/sucs_mutability.c and in Public/0.1.0/sucd/NamesList.txt):
#   - RENAMES:    codepoint -> effective name (old UCD name preserved in
#                 NameAliases.txt / NamesList.txt annotations)
#   - DELETIONS:  deprecated codepoints removed from the database entirely
#   - RELOCATIONS: source codepoint removed; the character lives at the
#                 native archive codepoint (outside the bridge table)
SUVMP_RENAMES = {
    0xFE18: "PRESENTATION FORM FOR VERTICAL RIGHT WHITE LENTICULAR BRACKET",
    0x2118: "WEIERSTRASS ELLIPTIC FUNCTION",
    0x034F: "COMBINING GRAPHEME SEPARATOR INHIBITOR",
    0x01A2: "LATIN CAPITAL LETTER GHA",
    0x01A3: "LATIN SMALL LETTER GHA",
    0xA015: "YI SYLLABLE ITERATION MARK",
    0xFEFF: "BYTE ORDER MARK",
    # Unicode 18.0 NameAliases corrections (historical-correction renames):
    0x0616: "ARABIC SMALL HIGH LIGATURE ALEF WITH YEH BARREE",
    0x0709: "SYRIAC SUBLINEAR COLON SKEWED LEFT",
    0x0CDE: "KANNADA LETTER LLLA",
    0x0E9D: "LAO LETTER FO FON",
    0x0E9F: "LAO LETTER FO FAY",
    0x0EA3: "LAO LETTER RO",
    0x0EA5: "LAO LETTER LO",
    0x0FD0: "TIBETAN MARK BKA- SHOG GI MGO RGYAN",
    0x11EC: "HANGUL JONGSEONG YESIEUNG-KIYEOK",
    0x11ED: "HANGUL JONGSEONG YESIEUNG-SSANGKIYEOK",
    0x11EE: "HANGUL JONGSEONG SSANGYESIEUNG",
    0x11EF: "HANGUL JONGSEONG YESIEUNG-KHIEUKH",
    0x1BBD: "SUNDANESE LETTER ARCHAIC I",
    0x2448: "MICR ON US SYMBOL",
    0x2449: "MICR DASH SYMBOL",
    0x2B7A: "LEFTWARDS TRIANGLE-HEADED ARROW WITH DOUBLE VERTICAL STROKE",
    0x2B7C: "RIGHTWARDS TRIANGLE-HEADED ARROW WITH DOUBLE VERTICAL STROKE",
    0xAA6E: "MYANMAR LETTER KHAMTI LLA",
    0x122D4: "CUNEIFORM SIGN NU11 TENU",
    0x122D5: "CUNEIFORM SIGN NU11 OVER NU11 BUR OVER BUR",
    0x12327: "CUNEIFORM SIGN KALAM",
    0x1680B: "BAMUM LETTER PHASE-A MAEMGBIEE",
    0x16881: "BAMUM LETTER PHASE-B PUNGGAAM",
    0x1688E: "BAMUM LETTER PHASE-B NGGOM",
    0x168DC: "BAMUM LETTER PHASE-C SHETFON",
    0x1697D: "BAMUM LETTER PHASE-E NGGOP",
    0x16E56: "MEDEFAIDRIN CAPITAL LETTER H",
    0x16E57: "MEDEFAIDRIN CAPITAL LETTER NG",
    0x16E76: "MEDEFAIDRIN SMALL LETTER H",
    0x16E77: "MEDEFAIDRIN SMALL LETTER NG",
    0x1B001: "HENTAIGANA LETTER E-1",
    0x1D0C5: "BYZANTINE MUSICAL SYMBOL FTHORA SKLIRON CHROMA VASIS",
    0x1E899: "MENDE KIKAKUI SYLLABLE M172 MBO",
    0x1E89A: "MENDE KIKAKUI SYLLABLE M174 MBOO",
}
SUVMP_DELETIONS = {0x0149, 0x0673, 0x206A, 0x206B, 0x206C, 0x206D,
                   0x206E, 0x206F, 0xE0001,
                   # Remaining Unicode 18.0 Deprecated-property codepoints
                   0x0F77, 0x0F79, 0x17A3, 0x17A4}
SUVMP_RELOCATIONS = {
    0x212B: 0x00120020,  # ANGSTROM SIGN -> DEPRECATED ANGSTROM SIGN ARCHIVE
}
# Canonical duplicates merged into their letters (canonical singleton
# decompositions in Unicode 18.0 UnicodeData.txt; no <tag>):
SUVMP_MERGES = {
    0x2126: 0x03A9,  # OHM SIGN -> GREEK CAPITAL LETTER OMEGA
    0x212A: 0x004B,  # KELVIN SIGN -> LATIN CAPITAL LETTER K
    0x2329: 0x3008,  # LEFT-POINTING ANGLE BRACKET -> LEFT ANGLE BRACKET
    0x232A: 0x3009,  # RIGHT-POINTING ANGLE BRACKET -> RIGHT ANGLE BRACKET
}

def detect_version(path, fallback):
    """Recover the Unicode version from a versioned UCD path (…/18.0.0/…)."""
    m = re.search(r"(\d+)\.(\d+)\.(\d+)", str(path).replace("\\", "/"))
    if m:
        return f"{m.group(1)}.{m.group(2)}"
    return fallback

def fetch_udata(path=None, version=SUCD_UNICODE_VERSION):
    if path and os.path.isfile(path):
        return path
    url = f"https://www.unicode.org/Public/{version}/ucd/UnicodeData.txt"
    dest = os.path.join(os.environ.get("TEMP", "."), "UnicodeData.txt")
    print(f"Downloading {url} ...")
    urllib.request.urlretrieve(url, dest)
    return dest

def parse_udata(path):
    entries = []
    with open(path, "r", encoding="utf-8") as f:
        for line in f:
            line = line.strip()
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
            # SUVMP 0.1.0 effective rectifications (see tables above).
            if (cp in SUVMP_DELETIONS or cp in SUVMP_RELOCATIONS
                    or cp in SUVMP_MERGES):
                continue
            name = SUVMP_RENAMES.get(cp, name)
            entries.append((cp, name))
    entries.sort(key=lambda x: x[0])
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

def write_header(count, out_path, version):
    with open(out_path, "w", encoding="utf-8") as f:
        f.write("#ifndef SUPERUNICODE_SUCS_UCD_NAMES_H\n")
        f.write("#define SUPERUNICODE_SUCS_UCD_NAMES_H\n\n")
        f.write('#include "sucs_types.h"\n')
        f.write('#include "sucs_compat.h"\n\n')
        f.write("#ifdef __cplusplus\n")
        f.write('extern "C" {\n')
        f.write("#endif\n\n")
        f.write("/* ========================================================================\n")
        f.write(f" * Unicode Character Database Name Lookup (Unicode {version})\n")
        f.write(" *\n")
        f.write(" * Names carry the SUVMP 0.1.0 effective rectifications (renames,\n")
        f.write(" * deletions, the U+212B relocation, and canonical-duplicate\n")
        f.write(" * merges) defined in\n")
        f.write(" * tools/gen_ucd_names.py and src/sucs_mutability.c; this is the\n")
        f.write(" * effective SuperUnicode 0.1.0 database, not raw UCD parity.\n")
        f.write(" *\n")
        f.write(" * Provides codepoint -> character name resolution for all named\n")
        f.write(" * codepoints in the Unicode Compatibility Range (0x000000 - 0x10FFFF).\n")
        f.write(" * Data is stored in a packed string pool with a sorted index table\n")
        f.write(" * for O(log n) binary search lookup.\n")
        f.write(" * ======================================================================== */\n\n")
        f.write(f"/* Total named codepoints in database */\n")
        f.write(f"#define SUCS_UCD_NAME_COUNT {count}\n\n")
        f.write("/* Index entry: codepoint -> name pool offset */\n")
        f.write("typedef struct {\n")
        f.write("    uint32_t cp;           /* Unicode codepoint */\n")
        f.write("    uint32_t name_offset;  /* Byte offset into sucs_ucd_name_pool[] */\n")
        f.write("    uint16_t name_length;  /* Length of name string in bytes */\n")
        f.write("} sucs_ucd_name_entry_t;\n\n")
        f.write("/* Sorted index table (binary-searchable by codepoint) */\n")
        f.write("extern const sucs_ucd_name_entry_t sucs_ucd_name_index[SUCS_UCD_NAME_COUNT];\n\n")
        f.write("/* Packed string pool containing all character names */\n")
        f.write("extern const char sucs_ucd_name_pool[];\n\n")
        f.write("/* ========================================================================\n")
        f.write(" * Lookup API\n")
        f.write(" * ======================================================================== */\n\n")
        f.write("/**\n")
        f.write(" * Returns the Unicode character name for a given codepoint.\n")
        f.write(" * Returns NULL if the codepoint has no name in the UCD.\n")
        f.write(" * Uses O(log n) binary search on the sorted index table.\n")
        f.write(" */\n")
        f.write("const char* sucs_ucd_get_name(sucs_char_t cp);\n\n")
        f.write("/**\n")
        f.write(" * Returns the length of the Unicode character name for a given codepoint.\n")
        f.write(" * Returns 0 if the codepoint has no name in the UCD.\n")
        f.write(" */\n")
        f.write("uint16_t sucs_ucd_name_length(sucs_char_t cp);\n\n")
        f.write("/**\n")
        f.write(" * Copies the Unicode character name for a given codepoint into out_buf.\n")
        f.write(" * Returns the number of bytes copied, or 0 if not found or buffer too small.\n")
        f.write(" */\n")
        f.write("uint16_t sucs_ucd_get_name_copy(sucs_char_t cp, char* out_buf, uint16_t buf_size);\n\n")
        f.write("#ifdef __cplusplus\n")
        f.write("}\n")
        f.write("#endif\n\n")
        f.write("#endif /* SUPERUNICODE_SUCS_UCD_NAMES_H */\n")

def write_source(pool, index, out_path, version):
    with open(out_path, "w", encoding="utf-8") as f:
        f.write('#include "superunicode/sucs_ucd_names.h"\n')
        f.write("#include <stdint.h>\n")
        f.write("#include <stdbool.h>\n\n")
        f.write("/* ========================================================================\n")
        f.write(f" * Auto-generated Unicode {version} Character Name Database\n")
        f.write(" * SUVMP 0.1.0 rectifications applied (see tools/gen_ucd_names.py);\n")
        f.write(" * this is the effective SuperUnicode 0.1.0 name database.\n")
        f.write(f" * Source: https://www.unicode.org/Public/{version}.0/ucd/UnicodeData.txt\n")
        f.write(f" * Entries: {len(index)} named codepoints\n")
        f.write(f" * Pool size: {len(pool)} bytes\n")
        f.write(" * ======================================================================== */\n\n")

        # Write string pool
        f.write("const char sucs_ucd_name_pool[] = {\n")
        for i in range(0, len(pool), 16):
            chunk = pool[i:i+16]
            hex_vals = ", ".join(f"0x{b:02x}" for b in chunk)
            f.write(f"    {hex_vals},\n")
        f.write("};\n\n")

        # Write index table
        f.write("const sucs_ucd_name_entry_t sucs_ucd_name_index[SUCS_UCD_NAME_COUNT] = {\n")
        for cp, offset, length in index:
            f.write(f"    {{ 0x{cp:08x}u, {offset:7d}u, {length:3d} }},\n")
        f.write("};\n\n")

        # Write lookup functions
        f.write("static int sucs_ucd_name_bsearch(sucs_char_t cp) {\n")
        f.write("    int lo = 0;\n")
        f.write("    int hi = SUCS_UCD_NAME_COUNT - 1;\n")
        f.write("    while (lo <= hi) {\n")
        f.write("        int mid = lo + (hi - lo) / 2;\n")
        f.write("        uint32_t mid_cp = sucs_ucd_name_index[mid].cp;\n")
        f.write("        if (cp < mid_cp) {\n")
        f.write("            hi = mid - 1;\n")
        f.write("        } else if (cp > mid_cp) {\n")
        f.write("            lo = mid + 1;\n")
        f.write("        } else {\n")
        f.write("            return mid;\n")
        f.write("        }\n")
        f.write("    }\n")
        f.write("    return -1;\n")
        f.write("}\n\n")

        f.write("const char* sucs_ucd_get_name(sucs_char_t cp) {\n")
        f.write("    int idx = sucs_ucd_name_bsearch(cp);\n")
        f.write("    if (idx < 0) return (const char*)0;\n")
        f.write("    return &sucs_ucd_name_pool[sucs_ucd_name_index[idx].name_offset];\n")
        f.write("}\n\n")

        f.write("uint16_t sucs_ucd_name_length(sucs_char_t cp) {\n")
        f.write("    int idx = sucs_ucd_name_bsearch(cp);\n")
        f.write("    if (idx < 0) return 0;\n")
        f.write("    return sucs_ucd_name_index[idx].name_length;\n")
        f.write("}\n\n")

        f.write("uint16_t sucs_ucd_get_name_copy(sucs_char_t cp, char* out_buf, uint16_t buf_size) {\n")
        f.write("    int idx = sucs_ucd_name_bsearch(cp);\n")
        f.write("    if (idx < 0) return 0;\n")
        f.write("    uint16_t len = sucs_ucd_name_index[idx].name_length;\n")
        f.write("    if (len >= buf_size) return 0;\n")
        f.write("    const char* src = &sucs_ucd_name_pool[sucs_ucd_name_index[idx].name_offset];\n")
        f.write("    for (uint16_t i = 0; i < len; i++) {\n")
        f.write("        out_buf[i] = src[i];\n")
        f.write("    }\n")
        f.write("    out_buf[len] = '\\0';\n")
        f.write("    return len;\n")
        f.write("}\n")

def main():
    udata_path = sys.argv[1] if len(sys.argv) > 1 else None
    version = sys.argv[2] if len(sys.argv) > 2 else detect_version(udata_path, SUCD_UNICODE_VERSION)
    path = fetch_udata(udata_path, version)
    print(f"Parsing {path} (Unicode {version}) ...")
    entries = parse_udata(path)
    print(f"Found {len(entries)} named codepoints")
    pool, index = build_pool_and_index(entries)
    print(f"String pool: {len(pool)} bytes, Index: {len(index)} entries")

    header_path = os.path.join(INCLUDE_DIR, "sucs_ucd_names.h")
    source_path = os.path.join(SRC_DIR, "sucs_ucd_names.c")

    print(f"Writing {header_path} ...")
    write_header(len(index), header_path, version)
    print(f"Writing {source_path} ...")
    write_source(pool, index, source_path, version)
    print("Done.")

if __name__ == "__main__":
    main()
