#!/usr/bin/env python3
"""
Compile SuperUnicode Versioned Mutability Policy (SUVMP) records from the
official Unicode 18.0 Character Database.

The compiler derives the mutation set for SuperUnicode 0.1.0:

  RENAME   39 NameAliases.txt ``correction`` aliases + 2 policy renames
  DELETE   PropList.txt ``Deprecated`` codepoints not claimed by policy
  MERGE    canonical-singleton duplicates chosen by the policy overlay
  RELOCATE the policy's archive relocation

and writes deterministic, sorted, LF-terminated outputs:

  Public/0.1.0/sucd/SUVMutations.txt      canonical mutation manifest
  src/sucs_mutability_rules.inc           generated C rule initializers
  Public/0.1.0/names/NameAliases.txt      rename-only alias map

It also verifies (never rewrites) the annotated
Public/0.1.0/sucd/NamesList.txt against the manifest.

Usage:
    python gen_suvmp.py                    # generate all compiled outputs
    python gen_suvmp.py --check            # verify outputs against U18 data
    python gen_suvmp.py --check-local      # offline consistency check only
    python gen_suvmp.py --verify-parity    # compare with committed C DB/rules
    python gen_suvmp.py --report           # print derived counts
    python gen_suvmp.py --ucd-dir DIR      # use local U18 UCD files
"""

import argparse
import hashlib
import os
import re
import sys
import tempfile
import urllib.request
from dataclasses import dataclass

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
PROJECT_ROOT = os.path.dirname(SCRIPT_DIR)
PUBLIC_DIR = os.path.join(PROJECT_ROOT, "Public", "0.1.0")
MANIFEST_PATH = os.path.join(PUBLIC_DIR, "sucd", "SUVMutations.txt")
ALIASES_PATH = os.path.join(PUBLIC_DIR, "names", "NameAliases.txt")
NAMESLIST_PATH = os.path.join(PUBLIC_DIR, "sucd", "NamesList.txt")
POLICY_PATH = os.path.join(SCRIPT_DIR, "suvmp_policy.txt")
RULES_INC_PATH = os.path.join(PROJECT_ROOT, "src", "sucs_mutability_rules.inc")
DB_PATH = os.path.join(PROJECT_ROOT, "src", "sucs_ucd_names.c")

UNICODE_VERSION = "18.0"
UCD_VERSION = "18.0.0"
SUVMP_VERSION = "0.1.0"
UCD_URL = "https://www.unicode.org/Public/" + UCD_VERSION + "/ucd/"

# Unicode 18.0 is immutable; pin the exact bytes used to compile 0.1.0.
PINNED_INPUTS = {
    "UnicodeData.txt": (
        "0736451de439ae7baf1425136617da495e09ee5afbe6e394374db7009ea08950",
        2243593,
    ),
    "NameAliases.txt": (
        "3d5cf5e468901b080cd99adf2230061b748083705fe633db43ac8b73ec7a13da",
        16714,
    ),
    "PropList.txt": (
        "f438f532e8737bb8a2702126cdf9c4af5e357c58c7acf9d9eb2fc7c1a1d955d6",
        149040,
    ),
    "NamesList.txt": (
        "e0732f7cb47a08ee2186c83a18a91ae277126e8099b53c432b4c3e32488dac9b",
        2113504,
    ),
}

ACTION_ORDER = ("RENAME", "DELETE", "RELOCATE", "MERGE")
ACTION_PAST = {
    "RENAME": "RENAMED",
    "DELETE": "DELETED",
    "RELOCATE": "RELOCATED",
    "MERGE": "MERGED",
}
REASON_NAMES = {
    "WRONG_NAME",
    "MISREPRESENTATIVE",
    "DEPRECATED",
    "VERSIONED_ALLOC",
    "REORGANIZED",
    "CLARIFICATION",
    "DUPLICATE",
    "MISCLASSIFIED",
    "HISTORICAL_CORRECTION",
    "SEMANTIC_CORRECTION",
    "COMPATIBILITY",
    "REPLACEMENT",
}
NATIVE_MIN = 0x00110000
NATIVE_MAX = 0x7FFFFFFE
INPUT_FILES = tuple(PINNED_INPUTS.keys())


class CompileError(Exception):
    pass


def format_cp(cp):
    """Annotated-list convention: 4 hex digits, 8 in the native space."""
    return "%08X" % cp if cp >= NATIVE_MIN else "%04X" % cp


@dataclass(frozen=True)
class Mutation:
    action: str
    reason: str
    source: int
    target: int
    name: str
    ucd_name: str
    origin: str

    def manifest_fields(self):
        return (
            self.action,
            self.reason,
            SUVMP_VERSION,
            format_cp(self.source),
            format_cp(self.target),
            self.name,
            self.ucd_name,
            self.origin,
        )


@dataclass
class Policy:
    version: str
    renames: dict
    reasons: dict
    merges: dict
    relocations: dict


def read_text(path):
    with open(path, "r", encoding="utf-8", errors="strict", newline=None) as handle:
        return handle.read()


def write_text(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as handle:
        handle.write(text)


def sha256_file(path):
    digest = hashlib.sha256()
    size = 0
    with open(path, "rb") as handle:
        while True:
            chunk = handle.read(1024 * 1024)
            if not chunk:
                break
            digest.update(chunk)
            size += len(chunk)
    return digest.hexdigest(), size


def ucd_cache_dir():
    return os.path.join(tempfile.gettempdir(), "superunicode-ucd-" + UCD_VERSION)


def resolve_inputs(ucd_dir=None):
    paths = {}
    target_dir = ucd_dir or ucd_cache_dir()
    if ucd_dir is None:
        os.makedirs(target_dir, exist_ok=True)
    for name in INPUT_FILES:
        path = os.path.join(target_dir, name)
        if not os.path.isfile(path):
            if ucd_dir is not None:
                raise CompileError("missing %s in --ucd-dir %s" % (name, ucd_dir))
            url = UCD_URL + name
            print("Downloading %s ..." % url)
            urllib.request.urlretrieve(url, path)
        expected_hash, expected_size = PINNED_INPUTS[name]
        actual_hash, actual_size = sha256_file(path)
        if actual_hash != expected_hash or actual_size != expected_size:
            raise CompileError(
                "input drift for %s\n  expected %s (%d bytes)\n  actual   %s (%d bytes)"
                % (name, expected_hash, expected_size, actual_hash, actual_size)
            )
        paths[name] = path
    return paths


def parse_unicodedata(path):
    names = {}
    singletons = {}
    with open(path, "r", encoding="utf-8", newline=None) as handle:
        for raw in handle:
            line = raw.strip()
            if not line or line.startswith("#"):
                continue
            fields = line.split(";")
            if len(fields) < 6:
                continue
            cp = int(fields[0], 16)
            name = fields[1].strip()
            names[cp] = name
            decomposition = fields[5].strip()
            if decomposition and "<" not in decomposition:
                tokens = decomposition.split()
                if len(tokens) == 1:
                    singletons[cp] = int(tokens[0], 16)
    return names, singletons


def parse_name_aliases(path):
    corrections = []
    with open(path, "r", encoding="utf-8", newline=None) as handle:
        for raw in handle:
            line = raw.strip()
            if not line or line.startswith("#"):
                continue
            fields = [field.strip() for field in line.split(";")]
            if len(fields) < 3:
                continue
            if fields[2] != "correction":
                continue
            corrections.append((int(fields[0], 16), fields[1]))
    corrections.sort(key=lambda item: item[0])
    return corrections


def parse_proplist_deprecated(path):
    deprecated = set()
    pattern = re.compile(
        r"^([0-9A-Fa-f]{4,6})(?:\.\.([0-9A-Fa-f]{4,6}))?\s*;\s*Deprecated\b"
    )
    with open(path, "r", encoding="utf-8", newline=None) as handle:
        for raw in handle:
            match = pattern.match(raw)
            if not match:
                continue
            first = int(match.group(1), 16)
            last = int(match.group(2), 16) if match.group(2) else first
            deprecated.update(range(first, last + 1))
    return deprecated


def parse_nameslist(path):
    """Return cp -> {name, aliases[], notes[]} for the annotated list."""
    entries = {}
    current = None
    entry_re = re.compile(r"^([0-9A-F]{4,8})\t(.*)$")
    with open(path, "r", encoding="utf-8", errors="replace", newline=None) as handle:
        for raw in handle:
            line = raw.rstrip("\n").rstrip("\r")
            match = entry_re.match(line)
            if match:
                cp = int(match.group(1), 16)
                current = {"name": match.group(2), "lines": []}
                entries[cp] = current
                continue
            if line.startswith("@@") or line.startswith("@"):
                current = None
                continue
            if current is None:
                continue
            current["lines"].append(line.strip())
    return entries


def parse_policy(path):
    version = None
    renames = {}
    reasons = {}
    merges = {}
    relocations = {}
    with open(path, "r", encoding="utf-8", newline=None) as handle:
        for raw in handle:
            line = raw.split("#", 1)[0].strip()
            if not line:
                continue
            fields = [field.strip() for field in line.split(";")]
            head = fields[0]
            if head.startswith("version "):
                version = head.split()[1]
                continue
            if head.startswith("rename "):
                match = re.match(r"rename\s+([0-9A-Fa-f]+)\s*->\s*(.+)", head)
                if not match:
                    raise CompileError("bad policy rename: %r" % line)
                cp = int(match.group(1), 16)
                name = match.group(2).strip()
                reason = fields[1] if len(fields) > 1 and fields[1] else None
                origin = fields[2] if len(fields) > 2 and fields[2] else "policy"
                if cp in renames:
                    raise CompileError("duplicate policy rename for U+%04X" % cp)
                renames[cp] = (name, reason, origin)
                continue
            if head.startswith("reason "):
                match = re.match(r"reason\s+([0-9A-Fa-f,\s]+?)\s*=\s*([A-Z_]+)", head)
                if not match:
                    raise CompileError("bad policy reason: %r" % line)
                reason = match.group(2)
                for token in match.group(1).split(","):
                    cp = int(token.strip(), 16)
                    if cp in reasons:
                        raise CompileError("duplicate reason override for U+%04X" % cp)
                    reasons[cp] = reason
                continue
            if head.startswith("merge "):
                match = re.match(
                    r"merge\s+([0-9A-Fa-f]+)\s*->\s*([0-9A-Fa-f]+)", head
                )
                if not match:
                    raise CompileError("bad policy merge: %r" % line)
                source = int(match.group(1), 16)
                target = int(match.group(2), 16)
                if source in merges:
                    raise CompileError("duplicate policy merge for U+%04X" % source)
                merges[source] = target
                continue
            if head.startswith("relocate "):
                match = re.match(
                    r"relocate\s+([0-9A-Fa-f]+)\s*->\s*([0-9A-Fa-f]+)", head
                )
                if not match:
                    raise CompileError("bad policy relocation: %r" % line)
                if len(fields) < 2 or not fields[1]:
                    raise CompileError("relocation target name missing: %r" % line)
                source = int(match.group(1), 16)
                target = int(match.group(2), 16)
                name = fields[1]
                reason = fields[2] if len(fields) > 2 and fields[2] else "MISREPRESENTATIVE"
                if source in relocations:
                    raise CompileError(
                        "duplicate policy relocation for U+%04X" % source
                    )
                relocations[source] = (target, name, reason)
                continue
            raise CompileError("unknown policy directive: %r" % line)
    if version is None:
        raise CompileError("policy is missing a version directive")
    return Policy(version, renames, reasons, merges, relocations)


def is_plain_name(name):
    return bool(name) and not (name.startswith("<") and name.endswith(">"))


def validate_name(name, what):
    if not is_plain_name(name):
        raise CompileError("%s has no plain Unicode name: %r" % (what, name))
    if not re.match(r"^[A-Z0-9][A-Z0-9 -]*$", name):
        raise CompileError("%s is not an uppercase ASCII UCD name: %r" % (what, name))


def build_mutations(udata_path, aliases_path, proplist_path, policy_path):
    names, singletons = parse_unicodedata(udata_path)
    corrections = parse_name_aliases(aliases_path)
    deprecated = parse_proplist_deprecated(proplist_path)
    policy = parse_policy(policy_path)

    if policy.version != SUVMP_VERSION:
        raise CompileError(
            "policy version %s does not match compiler version %s"
            % (policy.version, SUVMP_VERSION)
        )

    renames = {}
    origins = {}
    reasons = {}

    for cp, alias in corrections:
        raw = names.get(cp)
        if not is_plain_name(raw):
            raise CompileError("NameAliases correction U+%04X has no UCD name" % cp)
        if alias == raw:
            raise CompileError("NameAliases correction U+%04X is a no-op" % cp)
        validate_name(alias, "NameAliases correction for U+%04X" % cp)
        renames[cp] = alias
        origins[cp] = "UCD 18.0 NameAliases correction"
        reasons[cp] = "HISTORICAL_CORRECTION"

    for cp, (name, reason, origin) in sorted(policy.renames.items()):
        if cp in renames:
            raise CompileError("policy rename overlaps NameAliases for U+%04X" % cp)
        raw = names.get(cp)
        if not is_plain_name(raw):
            raise CompileError("policy rename U+%04X has no UCD name" % cp)
        if name == raw:
            raise CompileError("policy rename U+%04X is a no-op" % cp)
        validate_name(name, "policy rename for U+%04X" % cp)
        renames[cp] = name
        origins[cp] = origin
        reasons[cp] = reason or "MISREPRESENTATIVE"

    for cp, reason in sorted(policy.reasons.items()):
        if cp not in renames:
            raise CompileError("reason override for non-renamed U+%04X" % cp)
        if reason not in REASON_NAMES:
            raise CompileError("unknown policy reason %r" % reason)
        reasons[cp] = reason

    for cp in renames:
        if reasons[cp] not in REASON_NAMES:
            raise CompileError("unknown derived reason %r" % reasons[cp])

    merge_sources = set(policy.merges)
    relocate_sources = set(policy.relocations)

    for cp, target in sorted(policy.merges.items()):
        raw = names.get(cp)
        if not is_plain_name(raw):
            raise CompileError("merge source U+%04X has no UCD name" % cp)
        if singletons.get(cp) != target:
            raise CompileError(
                "merge source U+%04X is not canonical singleton U+%04X (got %s)"
                % (cp, target, singletons.get(cp))
            )
        target_name = names.get(target)
        if not is_plain_name(target_name):
            raise CompileError("merge target U+%04X is not an assigned character" % target)
        if target in renames:
            raise CompileError("merge target U+%04X is itself renamed" % target)

    for cp, (target, target_name, reason) in sorted(policy.relocations.items()):
        raw = names.get(cp)
        if not is_plain_name(raw):
            raise CompileError("relocation source U+%04X has no UCD name" % cp)
        if target in names:
            raise CompileError(
                "relocation target U+%04X is already assigned in UnicodeData" % target
            )
        if not (NATIVE_MIN <= target <= NATIVE_MAX):
            raise CompileError(
                "relocation target U+%04X is outside the native space" % target
            )
        validate_name(target_name, "relocation target U+%04X" % target)
        if reason not in REASON_NAMES:
            raise CompileError("unknown relocation reason %r" % reason)

    for cp in deprecated:
        if cp in merge_sources or cp in relocate_sources:
            continue
        if cp in renames:
            raise CompileError(
                "U+%04X is both deprecated and renamed; declare precedence in policy" % cp
            )
        raw = names.get(cp)
        if not is_plain_name(raw):
            raise CompileError("deprecated U+%04X has no UCD name" % cp)

    claimed = set(renames) | merge_sources | relocate_sources
    if len(claimed) != len(renames) + len(merge_sources) + len(relocate_sources):
        raise CompileError("a codepoint appears in more than one mutation class")

    records = []
    for cp in sorted(renames):
        records.append(
            Mutation(
                "RENAME",
                reasons[cp],
                cp,
                cp,
                renames[cp],
                names[cp],
                origins[cp],
            )
        )
    for cp in sorted(deprecated - merge_sources - relocate_sources):
        records.append(
            Mutation(
                "DELETE",
                "DEPRECATED",
                cp,
                cp,
                "",
                names[cp],
                "UCD 18.0 PropList Deprecated",
            )
        )
    for cp in sorted(relocate_sources):
        target, target_name, reason = policy.relocations[cp]
        records.append(
            Mutation(
                "RELOCATE",
                reason,
                cp,
                target,
                target_name,
                names[cp],
                "policy",
            )
        )
    for cp in sorted(merge_sources):
        records.append(
            Mutation(
                "MERGE",
                "DUPLICATE",
                cp,
                policy.merges[cp],
                names[policy.merges[cp]],
                names[cp],
                "policy",
            )
        )
    records.sort(key=lambda record: (ACTION_ORDER.index(record.action), record.source))

    effective = {}
    removed = merge_sources | relocate_sources | (deprecated - merge_sources - relocate_sources)
    for cp, name in names.items():
        if not is_plain_name(name) or cp in removed:
            continue
        effective[cp] = renames.get(cp, name)
    seen = {}
    for cp, name in effective.items():
        if name in seen:
            raise CompileError(
                "effective name collision: U+%04X and U+%04X are both %r"
                % (seen[name], cp, name)
            )
        seen[name] = cp

    return records, names, effective, policy


def count_actions(records):
    counts = {action: 0 for action in ACTION_ORDER}
    for record in records:
        counts[record.action] += 1
    return counts


def manifest_text(records):
    counts = count_actions(records)
    lines = [
        "# SUVMutations.txt - SuperUnicode Versioned Mutability Policy (SUVMP) "
        + SUVMP_VERSION,
        "#",
        "# Canonical, compiled mutation manifest. Do not edit by hand; regenerate",
        "# with tools/gen_suvmp.py from the pinned Unicode 18.0 inputs below.",
        "#",
        "# Inputs:",
    ]
    for name in INPUT_FILES:
        digest, size = PINNED_INPUTS[name]
        lines.append("#   %-16s sha256=%s bytes=%d" % (name, digest, size))
    lines.extend(
        [
            "#",
            "# Derived counts: "
            + " ".join("%s=%d" % (action, counts[action]) for action in ACTION_ORDER),
            "#",
            "# Format: action;reason;version;source;target;name;ucd_name;origin",
            "#   source/target are hexadecimal codepoints (U+%04X minimum width).",
            "#   name is the effective name for RENAME/RELOCATE and the target",
            "#   character name for MERGE; empty for DELETE.",
            "#   ucd_name is the raw Unicode 18.0 name of the source codepoint.",
            "#   origin records the derivation: UCD file or SuperUnicode policy.",
            "#",
        ]
    )
    for record in records:
        lines.append(";".join(record.manifest_fields()))
    return "\n".join(lines) + "\n"


def c_string(value):
    escaped = value.replace("\\", "\\\\").replace('"', '\\"')
    return '"' + escaped + '"'


def rules_inc_text(records):
    lines = [
        "/*",
        " * AUTO-GENERATED by tools/gen_suvmp.py - do not edit.",
        " *",
        " * SuperUnicode 0.1.0 Unicode-derived SUVMP rules compiled from the pinned",
        " * Unicode 18.0 UCD inputs recorded in Public/0.1.0/sucd/SUVMutations.txt.",
        " * Native ALLOCATE rules remain handwritten in sucs_mutability.c.",
        " */",
    ]
    for record in records:
        lines.extend(
            [
                "{",
                "    SUCS_VERSION_0_1_0,",
                "    SUCS_SUVMP_ACTION_%s," % record.action,
                "    SUCS_SUVMP_REASON_%s," % record.reason,
                "    0x%08Xu," % record.source,
                "    0x%08Xu," % record.target,
                "    "
                + (
                    c_string(record.name)
                    if record.action in ("RENAME", "RELOCATE")
                    else "NULL"
                ),
                "},",
            ]
        )
    return "\n".join(lines) + "\n"


def name_aliases_text(records):
    lines = [
        "# NameAliases.txt - SUVMP 0.1.0 rename aliases",
        "# Format: <codepoint>;<raw Unicode 18.0 name>;<effective SUVMP 0.1.0 name>",
        "#",
        "# Only RENAME records belong here: a rename preserves the codepoint's",
        "# identity and therefore is a genuine name alias. DELETED, MERGED and",
        "# RELOCATED records are not aliases; their authoritative records live in",
        "# ../sucd/SUVMutations.txt.",
        "#",
        "# Generated by tools/gen_suvmp.py from the pinned Unicode 18.0 inputs.",
    ]
    for record in records:
        if record.action != "RENAME":
            continue
        lines.append(
            "%08X;%s;%s" % (record.source, record.ucd_name, record.name)
        )
    return "\n".join(lines) + "\n"


def verify_nameslist_with_names(records, names, nameslist_path):
    """Verify the annotated list, including merge target UCD names."""
    entries = parse_nameslist(nameslist_path)
    errors = []
    for record in records:
        cp_text = format_cp(record.source)
        entry = entries.get(record.source)
        if entry is None:
            errors.append("U+%s missing from %s" % (cp_text, nameslist_path))
            continue
        expected_heading = {
            "RENAME": record.name,
            "DELETE": "<deleted>",
            "MERGE": "<merged>",
            "RELOCATE": "<relocated>",
        }[record.action]
        if entry["name"] != expected_heading:
            errors.append(
                "U+%s heading is %r, expected %r"
                % (cp_text, entry["name"], expected_heading)
            )
        joined = "\n".join(entry["lines"])
        expected_ucd = "= UCD 18.0: " + record.ucd_name
        if expected_ucd not in joined:
            errors.append("U+%s missing %r" % (cp_text, expected_ucd))
        expected_note = "* SUVMP %s: %s (%s)" % (
            SUVMP_VERSION,
            ACTION_PAST[record.action],
            record.reason,
        )
        if expected_note not in joined:
            errors.append("U+%s missing %r" % (cp_text, expected_note))
        if record.action == "MERGE":
            expected_ref = "x (%s - %s)" % (names[record.target], format_cp(record.target))
            if expected_ref not in joined:
                errors.append("U+%s missing %r" % (cp_text, expected_ref))
        elif record.action == "RELOCATE":
            expected_ref = "x (%s - %s)" % (record.name, format_cp(record.target))
            if expected_ref not in joined:
                errors.append("U+%s missing %r" % (cp_text, expected_ref))
            target_text = format_cp(record.target)
            target_entry = entries.get(record.target)
            if target_entry is None:
                errors.append("relocation target U+%s missing" % target_text)
            else:
                if target_entry["name"] != record.name:
                    errors.append(
                        "relocation target U+%s heading is %r, expected %r"
                        % (target_text, target_entry["name"], record.name)
                    )
                target_joined = "\n".join(target_entry["lines"])
                marker = "* SUVMP %s relocation of 0x%08X" % (
                    SUVMP_VERSION,
                    record.source,
                )
                if marker not in target_joined:
                    errors.append(
                        "relocation target U+%s missing %r" % (target_text, marker)
                    )
    if errors:
        raise CompileError(
            "annotated NamesList verification failed:\n  " + "\n  ".join(errors)
        )


def parse_manifest(path):
    records = []
    for raw in read_text(path).splitlines():
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        fields = line.split(";")
        if len(fields) != 8:
            raise CompileError("bad manifest row: %r" % line)
        action, reason, version, source, target, name, ucd_name, origin = fields
        if version != SUVMP_VERSION:
            raise CompileError("manifest row has version %r" % version)
        records.append(
            Mutation(
                action,
                reason,
                int(source, 16),
                int(target, 16),
                name,
                ucd_name,
                origin,
            )
        )
    return records


def parse_c_name_db(path):
    text = read_text(path)
    pool_match = re.search(
        r"const char sucs_ucd_name_pool\[\]\s*=\s*\{(.*?)\n\};", text, re.S
    )
    index_match = re.search(
        r"const sucs_ucd_name_entry_t\s+sucs_ucd_name_index\[[^\]]*\]\s*=\s*\{(.*?)\n\};",
        text,
        re.S,
    )
    if not pool_match or not index_match:
        raise CompileError("could not parse generated name database %s" % path)
    pool = bytes(
        int(value, 16)
        for value in re.findall(r"0x([0-9A-Fa-f]{2})", pool_match.group(1))
    )
    entries = {}
    for match in re.finditer(
        r"\{\s*0x([0-9A-Fa-f]+)u,\s*(\d+)u,\s*(\d+)\s*\}", index_match.group(1)
    ):
        cp = int(match.group(1), 16)
        offset = int(match.group(2))
        length = int(match.group(3))
        entries[cp] = pool[offset : offset + length].decode("ascii")
    return entries


def parse_c_rules_text(text):
    match = re.search(
        r"sucs_suvmp_default_rules\[\]\s*=\s*\{(.*?)\n\};", text, re.S
    )
    body = match.group(1) if match else text
    body = re.sub(r"/\*.*?\*/", "", body, flags=re.S)
    body = re.sub(r"^[ \t]*#.*$", "", body, flags=re.M)
    rules = []
    for block in re.finditer(r"\{\s*([^{}]*?)\s*\}", body, re.S):
        parts = [part.strip() for part in block.group(1).split(",") if part.strip()]
        if len(parts) < 6:
            continue
        action = parts[1].replace("SUCS_SUVMP_ACTION_", "")
        reason = parts[2].replace("SUCS_SUVMP_REASON_", "")

        def number(token):
            token = token.rstrip("uU")
            return int(token, 16) if token.lower().startswith("0x") else int(token)

        source = number(parts[3])
        target = number(parts[4])
        name = "" if parts[5] == "NULL" else parts[5].strip('"')
        rules.append((action, reason, source, target, name))
    return rules


def expected_rule_tuples(records):
    return [
        (
            record.action,
            record.reason,
            record.source,
            record.target,
            record.name if record.action in ("RENAME", "RELOCATE") else "",
        )
        for record in records
    ]


def compare_text(label, expected, actual):
    if expected == actual:
        return True
    expected_lines = expected.splitlines()
    actual_lines = actual.splitlines()
    print("DRIFT: %s" % label)
    for index in range(max(len(expected_lines), len(actual_lines))):
        want = expected_lines[index] if index < len(expected_lines) else "<missing>"
        got = actual_lines[index] if index < len(actual_lines) else "<missing>"
        if want != got:
            print("  line %d" % (index + 1))
            print("    expected: %r" % want)
            print("    actual:   %r" % got)
            break
    return False


def expected_name_db_text(records, udata_path, version):
    sys.path.insert(0, SCRIPT_DIR)
    import gen_ucd_names

    renames = {
        record.source: record.name for record in records if record.action == "RENAME"
    }
    removed = {record.source for record in records if record.action != "RENAME"}
    entries = gen_ucd_names.parse_udata(
        udata_path,
        (renames, removed),
        version,
    )
    pool, index = gen_ucd_names.build_pool_and_index(entries)
    return (
        gen_ucd_names.header_text(len(index), version),
        gen_ucd_names.source_text(pool, index, version),
        len(index),
    )


def generate_all(records, names, udata_path):
    texts = {
        MANIFEST_PATH: manifest_text(records),
        RULES_INC_PATH: rules_inc_text(records),
        ALIASES_PATH: name_aliases_text(records),
    }
    header, source, count = expected_name_db_text(records, udata_path, UNICODE_VERSION)
    texts[os.path.join(PROJECT_ROOT, "include", "superunicode", "sucs_ucd_names.h")] = header
    texts[DB_PATH] = source
    return texts, count


def check_texts(texts):
    ok = True
    for path, expected in texts.items():
        actual = read_text(path) if os.path.isfile(path) else ""
        ok = compare_text(os.path.relpath(path, PROJECT_ROOT), expected, actual) and ok
    return ok


def check_local(records):
    ok = True
    names = {record.source: record.ucd_name for record in records}
    for record in records:
        if record.action == "MERGE":
            names[record.target] = record.name
    expected_manifest = manifest_text(records)
    expected_inc = rules_inc_text(records)
    expected_aliases = name_aliases_text(records)

    ok = compare_text("SUVMutations.txt", expected_manifest, read_text(MANIFEST_PATH)) and ok
    ok = compare_text(
        "sucs_mutability_rules.inc", expected_inc, read_text(RULES_INC_PATH)
    ) and ok
    ok = compare_text("NameAliases.txt", expected_aliases, read_text(ALIASES_PATH)) and ok

    db = parse_c_name_db(DB_PATH)
    for record in records:
        if record.action == "RENAME":
            if db.get(record.source) != record.name:
                print(
                    "DRIFT: name DB U+%04X is %r, expected %r"
                    % (record.source, db.get(record.source), record.name)
                )
                ok = False
        else:
            if record.source in db:
                print("DRIFT: name DB still contains U+%04X" % record.source)
                ok = False
        if record.action == "MERGE" and record.target not in db:
            print("DRIFT: name DB missing merge target U+%04X" % record.target)
            ok = False

    counts = count_actions(records)
    if counts != {"RENAME": 41, "DELETE": 13, "RELOCATE": 1, "MERGE": 4}:
        print("DRIFT: unexpected action counts %r" % (counts,))
        ok = False

    try:
        verify_nameslist_with_names(records, names, NAMESLIST_PATH)
    except CompileError as error:
        print("DRIFT: %s" % error)
        ok = False

    if ok:
        print(
            "Manifest, generated C rules, aliases, name DB state, and annotated "
            "NamesList are consistent (RENAME=41 DELETE=13 RELOCATE=1 MERGE=4)."
        )
    return ok


def verify_parity(records, effective, names):
    ok = True
    db = parse_c_name_db(DB_PATH)
    print(
        "Committed name DB: %d entries; manifest-effective names: %d entries"
        % (len(db), len(effective))
    )
    if set(db) != set(effective):
        missing = sorted(set(effective) - set(db))
        extra = sorted(set(db) - set(effective))
        if missing:
            print("  missing codepoints: %s" % ", ".join("U+%04X" % cp for cp in missing[:20]))
        if extra:
            print("  extra codepoints: %s" % ", ".join("U+%04X" % cp for cp in extra[:20]))
        ok = False
    differences = 0
    for cp in sorted(set(db) & set(effective)):
        if db[cp] != effective[cp]:
            if differences < 20:
                print(
                    "  name diff U+%04X: db=%r expected=%r"
                    % (cp, db[cp], effective[cp])
                )
            differences += 1
    if differences:
        print("  total name differences: %d" % differences)
        ok = False

    expected_rules = expected_rule_tuples(records)
    if os.path.isfile(RULES_INC_PATH):
        actual_rules = parse_c_rules_text(read_text(RULES_INC_PATH))
        print("Committed rule include: %d rules" % len(actual_rules))
    else:
        actual_rules = parse_c_rules_text(read_text(os.path.join(PROJECT_ROOT, "src", "sucs_mutability.c")))
        allocations = [rule for rule in actual_rules if rule[0] == "ALLOCATE"]
        actual_rules = [rule for rule in actual_rules if rule[0] != "ALLOCATE"]
        print(
            "Committed C rules: %d Unicode-derived + %d native allocations"
            % (len(actual_rules), len(allocations))
        )
        if len(allocations) != 8:
            print("  expected 8 native ALLOCATE rules, found %d" % len(allocations))
            ok = False
    if len(actual_rules) != len(expected_rules):
        print(
            "  rule count mismatch: committed=%d manifest=%d"
            % (len(actual_rules), len(expected_rules))
        )
        ok = False
    committed_set = set(actual_rules)
    expected_set = set(expected_rules)
    for rule in sorted(expected_set - committed_set):
        print("  missing rule: %r" % (rule,))
        ok = False
    for rule in sorted(committed_set - expected_set):
        print("  extra rule: %r" % (rule,))
        ok = False

    if ok:
        print("Golden parity established against the committed C database and rule table.")
    return ok


def report(records, effective):
    counts = count_actions(records)
    print("SUVMP %s derived from Unicode %s" % (SUVMP_VERSION, UNICODE_VERSION))
    for action in ACTION_ORDER:
        print("  %-9s %d" % (action, counts[action]))
    print("  effective named characters: %d" % len(effective))
    for action in ACTION_ORDER:
        print("%s:" % action)
        for record in records:
            if record.action != action:
                continue
            if action == "RENAME":
                print("  U+%04X -> %s (%s)" % (record.source, record.name, record.reason))
            elif action == "DELETE":
                print("  U+%04X (%s)" % (record.source, record.ucd_name))
            else:
                print(
                    "  U+%04X -> U+%04X (%s)"
                    % (record.source, record.target, record.reason)
                )


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ucd-dir", help="directory containing the four U18 UCD files")
    parser.add_argument("--check", action="store_true", help="verify all generated outputs")
    parser.add_argument(
        "--check-local",
        action="store_true",
        help="offline consistency check (no U18 inputs required)",
    )
    parser.add_argument(
        "--verify-parity",
        action="store_true",
        help="compare derived data with the committed C database and rule table",
    )
    parser.add_argument("--report", action="store_true", help="print derived records")
    args = parser.parse_args(argv)

    if args.check_local:
        records = parse_manifest(MANIFEST_PATH)
        try:
            ok = check_local(records)
        except CompileError as error:
            print("error: %s" % error)
            return 1
        return 0 if ok else 1

    inputs = resolve_inputs(args.ucd_dir)
    policy = parse_policy(POLICY_PATH)
    records, names, effective, policy = build_mutations(
        inputs["UnicodeData.txt"],
        inputs["NameAliases.txt"],
        inputs["PropList.txt"],
        POLICY_PATH,
    )

    counts = count_actions(records)
    if counts != {"RENAME": 41, "DELETE": 13, "RELOCATE": 1, "MERGE": 4}:
        print("error: derived counts %r do not match the locked 0.1.0 set" % (counts,))
        return 1

    verify_nameslist_with_names(records, names, NAMESLIST_PATH)

    if args.report:
        report(records, effective)
        return 0

    if args.verify_parity:
        return 0 if verify_parity(records, effective, names) else 1

    texts, db_count = generate_all(records, names, inputs["UnicodeData.txt"])
    if db_count != 41214:
        print("error: derived name DB has %d entries, expected 41214" % db_count)
        return 1

    if args.check:
        ok = check_texts(texts)
        if ok:
            print(
                "All compiled outputs match the pinned Unicode 18.0 inputs "
                "(RENAME=41 DELETE=13 RELOCATE=1 MERGE=4; name DB=%d)." % db_count
            )
        return 0 if ok else 1

    if not args.check:
        for path, text in texts.items():
            write_text(path, text)
            print("Wrote %s" % os.path.relpath(path, PROJECT_ROOT))
        print(
            "Compiled SUVMP %s: RENAME=%d DELETE=%d RELOCATE=%d MERGE=%d; "
            "name DB=%d entries."
            % (
                SUVMP_VERSION,
                counts["RENAME"],
                counts["DELETE"],
                counts["RELOCATE"],
                counts["MERGE"],
                db_count,
            )
        )
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except CompileError as error:
        print("error: %s" % error, file=sys.stderr)
        sys.exit(1)
