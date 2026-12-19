# SUTR-6 — Unicode Compatibility Bridge

**Standard ID:** SUTR-6
**Status:** 0.1.0 — Published
**Scope:** The positional Unicode Compatibility Space `0x000000`–`0x10FFFF` and its versioned assignment
**Applies To:** every SuperUnicode consumer; text interchange with Unicode systems
**Last Updated:** 2026-12-19

---

## 1. Overview

Codepoints `0x000000`–`0x10FFFF` occupy the same numeric positions as Unicode
codepoints of the same value. This is the *Unicode Compatibility Space*. The
baseline data at those positions is the Unicode Character Database; the
effective character assignment is resolved through SUVMP at a declared
SuperUnicode version.

```text
SUCS 0x000000 ↔ U+000000   // same numeric position
SUCS 0x10FFFF ↔ U+10FFFF   // the ceiling of the bridge
```

### 1.1 Why it matters

A conlang or neography that has graduated into the Unicode standard is already
allocated a numeric position. SuperUnicode keeps that position: graduation is
a bookkeeping event for the number, not a renumbering. A conlang encoded in
the bridge today keeps its numeric value when it is encoded natively
tomorrow.

That positional argument is the point of the design. It is *not* a claim of
eternal character identity: SUVMP (the SuperUnicode Versioned Mutability
Policy, `sucs_mutability.h`) explicitly rejects Unicode's Stability Policy, so
a name or allocation in the bridge may be renamed, relocated, merged or
deleted by a later versioned rule. Consumers must resolve a character at a
version rather than assume the Unicode assignment is frozen.

---

## 2. The Guarantee

Four properties, all normative:

**1. Bidirectional and lossless at the baseline.** `sucs_downcast()` of a
bridged codepoint yields the identical Unicode value, and every Unicode
codepoint has a SuperUnicode position. No information is added, removed, or
transformed at the numeric boundary.

**2. Positional, not identity-based.** Positions follow Unicode's numbering
and do **not** change when Unicode publishes new versions, new blocks, or new
codepoints. This is a statement about *numbers*, not about the characters
assigned to them: SUVMP may rectify the effective name or allocation at a
position.

**3. Growth without renumbering.** New Unicode codepoints appear at the same
numeric values they occupy in Unicode. The bridge tracks Unicode growth with no
translation table, no surrogate escape, and no renumbering of existing text.

**4. Versioned assignment.** The effective character at a position is a
function of the SuperUnicode version. No codepoint, name, or allocation is
guaranteed frozen across versions (SUVMP rule 1). History is queryable through
`sucs_suvmp_get_history()`.

The bridge stops exactly where the System Control Plane begins: above
`0x10FFFF`, SuperUnicode is fully its own system (SUTR-0 §4).

---

## 3. Positions Are Fixed; Data and Assignments Are Versioned

> The **position** is fixed: `0x1F600` always corresponds to the Unicode
> position U+1F600. The **data** published about it is regenerated from a
> concrete Unicode release, and the **effective assignment** is rectified by
> SUVMP rules at a version.

Adopting Unicode 19 would change the tables, not the positions. Adopting a
new SUVMP rule could change the name or state reported at a position without
moving it. Both are versioned events.

The current synchronized release is queryable at compile time:

| Macro | Value | Meaning |
|-------|-------|---------|
| `SUCS_UNICODE_VERSION_MAJOR` / `_MINOR` | `18` / `0` | Unicode release the UCS/UCB data is synchronized with |
| `SUCS_UCD_UNICODE_VERSION` | `1800` | Same, packed as `major * 100 + minor` |
| `SUCS_UCD_BLOCK_COUNT` | `353` | Unicode blocks in `sucs_compat.h` |
| `SUCS_UCD_NAME_COUNT` | `41214` | Named codepoints in `sucs_ucd_names.h` (SUVMP 0.1.0 effective: 41232 raw U18 names − 13 deletions − 0 relocations − 5 merges) |

`SUCS_UNICODE_MAX_COMPAT` fixes the bridge ceiling at `0x0010FFFFUL`, and is
independent of the synchronized release: it does not move when Unicode grows,
because the bridge ceiling is a SuperUnicode constant, not a Unicode one.

---

## 4. Adopting a New Unicode Release

The tables are regenerated from `unicode.org/Public/<version>/ucd/` by
`superunicode/tools/gen_ucd_names.py`, which carries the target version in
`SUCD_UNICODE_VERSION` and resolves the download and output paths from it.
Adopting a release means updating that constant, regenerating
`sucs_compat.h`, `sucs_ucd_names.h` and `sucs_ucd_names.c`, and updating the
pinned expectations in the test suite. The generator applies the SUVMP
0.1.0 rectifications (renames, deletions, U+212B merge) defined in
`tools/gen_ucd_names.py`, so the generated name table carries effective
SuperUnicode 0.1.0 names rather than raw UCD parity.

### 4.1 Test-Pinned Values

`test_sucs_ucd` pins the version, block count and name count, and asserts
block sortedness, non-overlap, and the Unicode 18 additions. A **partial**
bump — new macro without regenerated tables, or vice versa — therefore fails
the build rather than shipping inconsistent data. The suite also pins the
practical edge cases of the generated name table:

- The `First`/`Last` range markers of a block (`<CJK Ideograph, First>`) carry
  **no** name, so `0x4E00` and `0x9FFF` look up as unnamed even though
  `0x4E01`–`0x9FFE` are named.
- Unassigned codepoints look up as unnamed; `0x18E00` is unassigned, so the
  Jurchen block is probed at its first assigned codepoint, `0x191A0`.
- The packed name pool stores names **without** a NUL terminator, and
  `sucs_ucd_get_name()` returns a non-NUL-terminated slice. Callers compare
  with `memcmp` over `sucs_ucd_name_length()` bytes; the
  `sucs_ucd_get_name_copy()` variant is the one that NUL-terminates.

---

## 5. ExtSUCS Shares This Data Set

`superunicode_extended` keeps **no UCD tables of its own**:

- `extsucs_compat.h` re-exports the base block table and adds the aliases
  `EXTSUCS_UNICODE_VERSION_MAJOR`, `EXTSUCS_UNICODE_VERSION_MINOR`,
  `EXTSUCS_UCD_UNICODE_VERSION` and `EXTSUCS_UCD_BLOCK_COUNT`.
- `extsucs_ucd_names.h` re-exports the base name API and adds
  `EXTSUCS_UCD_NAME_COUNT`.
- `extsucs_ucd_names.c` delegates name lookups to the base implementation, and
  `extsucs_ucd_block_lookup()` / `extsucs_is_in_ucd_block()` wrap the base
  block table.

So both modules always report the same Unicode release, by construction rather
than by convention. `test_extsucs_ucd` asserts that the ExtSUCS aliases equal
the base macros, so a **one-sided** bump — updating the base tables without
extending the aliases — also fails the build. The ExtSUCS test additionally
checks that a 64-bit value above the bridge ceiling is rejected rather than
silently truncated to 31 bits.

This delegation is a deliberate consequence of §2: if the two modules held
independent UCD snapshots, they could disagree about what `0x1F600` is, and a
document that says "same numeric position" would mean two different things
depending on which library answered.

---

## 6. Compliance Matrix

| Requirement | Mandatory | Verification |
|-------------|-----------|--------------|
| `0x000000`–`0x10FFFF` uses Unicode's numeric positions, both directions | Yes | `sucs_downcast()`; `test_sucs_ucd` |
| Positions follow Unicode numbering; assignments are SUVMP-versioned | Yes | `SUCS_UNICODE_MAX_COMPAT` = `0x0010FFFFUL`; `sucs_suvmp_resolve()` |
| No codepoint, name or allocation is guaranteed frozen across versions | Yes | `sucs_mutability.h` (SUVMP); `test_sucs_mutability` |
| Bridge ceiling does not move with Unicode releases | Yes | Constant independent of `SUCD_UNICODE_VERSION` |
| Version, block count and name count queryable at compile time | Yes | Four macros in `sucs_compat.h` / `sucs_ucd_names.h` |
| Blocks sorted and non-overlapping | Yes | `test_sucs_ucd` |
| `First`/`Last` range markers carry no name | Yes | `0x4E00`, `0x9FFF` unnamed |
| Unassigned codepoints carry no name | Yes | `0x18E00` unnamed; `0x191A0` named |
| Packed pool is not NUL-terminated | Yes | `memcmp` + `sucs_ucd_name_length()` |
| `sucs_ucd_get_name_copy()` NUL-terminates | Yes | Copy variant test |
| Partial Unicode bump fails the build | Yes | `test_sucs_ucd` pinned values |
| ExtSUCS holds no independent UCD tables | Yes | `extsucs_ucd_names.c` delegates |
| ExtSUCS aliases match base macros | Yes | `test_extsucs_ucd` |
| One-sided bump fails the build | Yes | `test_extsucs_ucd` |
| Above-bridge 64-bit values rejected, not truncated | Yes | `test_extsucs_ucd` 64-bit guards |
| Regeneration is scripted from the UCD | Yes | `gen_ucd_names.py`, `SUCD_UNICODE_VERSION` |

---

## 7. Terms & Conventions

- **Unicode Compatibility Bridge** — the correspondence between
  `0x000000`–`0x10FFFF` and Unicode codepoints of the same numeric value.
- **Unicode Compatibility Space** — the bridged region itself.
- **SUVMP** — the SuperUnicode Versioned Mutability Policy
  (`sucs_mutability.h`), the explicit antithesis of the Unicode Stability
  Policy: names and allocations are versioned and may be rectified.
- **`SUCS_UNICODE_MAX_COMPAT`** — the bridge ceiling, `0x0010FFFFUL`.
- **UCD** — Unicode Character Database; the source of block and name data.
- **UCS** — Unicode Character Standard; the abstract repertoire.
- **UCB** — Unicode Code Block; the block table in `sucs_compat.h`.
- **`sucs_downcast()`** — the bidirectional bridge accessor.
- **Packed name pool** — the NUL-less concatenated name storage in
  `sucs_ucd_names.c`.
- **Range marker** — a `<Block, First>`/`<Block, Last>` pseudo-name, which is
  skipped by the name generator.
- **Graduation** — a conlang or script moving from the Native space into the
  bridge. The numeric position is preserved; the effective assignment remains
  subject to SUVMP at each version.
- **RNUR** — Reddit Neographical Unicode Registry; the Native-space
  coordinate system, outside the bridge by construction.
- **SUTR-0** — SUCS Core, which defines the bridge as one of three spaces.

---

**END OF SUTR-6**
