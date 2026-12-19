# SUTS-003 — System Locale Data & Formatting (SLDF)

**Standard ID:** SUTS-003
**Status:** Draft — Authoring
**Scope:** Modular Technical Specification (locale data & formatting)
**Applies To:** Base SUCS (Unicode Bridge, SCP, Native), ExtSUCS (unbounded arbitrary-precision plane), RCCR language and script subtags, the RNUR neography registry, SUCD property tables, SDF directional scopes, SUCA collation, the Native Math ExtSUCS space, system loggers, terminal drivers, the OpenWindows microkernel and shell
**Last Updated:** 2026-12-11

---

## 1. Introduction

Locale-specific formatting is the process of presenting numbers, dates, times,
and currency according to the conventions of a language and region. It is not a
property of a value: the integer `1234` is presented as `1,234.56` in one locale
and `1.234,56` in another, dates are ordered month-first in some locales and
day-first in others, and the sorting weight of a string depends on the locale's
collation rules. Every kernel subsystem that emits human-readable text — the
system logger, the terminal driver, the shell, the installer — consumes these
rules.

**SUTS-003 (SLDF) is the System Locale Data & Formatting specification.** It is
a core kernel primitive of the OpenWindows microkernel. SLDF establishes a
**binary-compiled, zero-allocation schema** for locale formatting data — number
systems, date/time patterns, and collation seeds — that bypasses text-based
markup at run time in favour of fixed-size, byte-aligned memory layouts
optimized for O(1) kernel execution. It is also styled the *System Locale Data Specification*; both
names denote this document.

A subsystem requests formatting rules for a context by its **RCCR subtag**. The
Reddit Conlang Code Registry (RCCR) is an out-of-band code registry for language
and script identification that allocates no codepoints (SUTR-8). The kernel
normalizes the subtag, hashes it, and indexes the matching `sldf_locale_t` block
in O(1) expected time.

### 1.1 OpenWindows kernel principles

In keeping with OpenWindows kernel principles, SLDF ditches run-time XML-style
markup parsers, dynamic resource bundles, and heap-resident object trees.
Instead, it defines a **compiled binary schema**: locale definitions are compiled to
immutable, statically-linked tables of fixed-size C structures. The kernel reads
a decimal separator, a negative-sign placement, or a date order directly from a
fixed memory offset. Lookup is a single probe of a fixed-size open-addressing
index built once over a static array, so a resolve performs a bounded number of
integer operations with no call to a general allocator.

### 1.2 Relationship to UTS #35 LDML: CLDR analog over SuperUnicode

**SLDF is a CLDR/LDML analog for SuperUnicode, not a Unicode-only CLDR port.**
It preserves CLDR's locale-data model: XML authoring, sparse per-locale data,
root + per-locale inheritance, aliases, canonical identifiers, `format` /
`stand-alone`, `formatLength`, symbols, patterns, number systems, calendar data,
collation options + rules, supplemental `likelySubtags`, context variants,
language + script + territory identification, and rendering conventions, as each
phase supplies them. SuperUnicode implementations replace Unicode-specific
components rather than changing the intended data model:

1. **SuperUnicode rendering + character types.** SuperUnicode scalar/string
   domains (SUCS SCP / Native / ExtSUCS), `sucs_ex_char_t`, SUTF/SUTR conversion,
   and SuperUnicode digits/symbols are used where Unicode rendering would be
   used; no Unicode-only output type is required. Per-module APIs state whether
   generated read-only metadata or rendered output uses `sucs_ex_char_t`, UTF-8
   display strings, or another SuperUnicode representation.
2. **SuperUnicode properties + shaping.** **SUCD** property tables, SuperUnicode
   case/segmentation/directional services, **SDF** directional scopes, and other
   SuperUnicode services replace Unicode property tables + Unicode shaping
   services where required. UnicodeSet syntax is accepted only in phases/modules
   that explicitly implement it; it is not silently narrowed to Unicode.
3. **SUCA collation.** Phase 5 uses **SUTS-001 SUCA**, SuperUnicode's collation
   engine, instead of Unicode collation / ICU collation. SLDF supplies generated
   inherited collation options + rules; raw CLDR collation syntax is evaluated
   only when the corresponding SUCA overlay conversion exists.
4. **RCCR + RNUR identity.** **RCCR** (Reddit Conlang Code Registry) language /
   script subtags + **RNUR** (RNUR neography registry) replace Unicode-only
   language/script provisioning where SuperUnicode extensions are needed. SLDF
   Core canonicalization + matching preserve standard CLDR-shaped tags for
   CLDR data while permitting SuperUnicode registry-backed identity. No private
   codepoint allocation or Unicode property inheritance is implicit.
5. **SuperUnicode locale + numbering.** Locale rendering uses SuperUnicode
   numbering-system digits + symbols, SuperUnicode separators, and SuperUnicode
   numeric `sucs_ex_char_t` output; no binary floating-point substitution is
   introduced merely to mimic Unicode/CLDR.

**Structural delivery differences from LDML.** LDML normally relies on runtime
resource-bundle parsers, dynamic pattern construction, heap-resident object
trees, locale caches, and user-space application runtimes. SLDF instead keeps
XML strictly on the build host; `sldf-xmlc` emits byte-aligned, statically
linked immutable C structures + generated indices in read-only memory. Runtime
is freestanding C99, zero-allocation, deterministic, no XML/file/dynamic data
loading, O(1) where generated indexing permits, bounded O(log N) where generated
sorted tables permit. Scope is kernel + system-locale primitives, not exclusion
from the CLDR analogy. Full CLDR conformance is **not** claimed until all
specified behaviors are implemented + tested; per-phase boundaries list what is
completed, partial, unsupported, deferred, or known-limited.

Where this document shares vocabulary with LDML/CLDR (decimal separator,
currency position, date order, likely subtags, calendar names, collation
strength, message formats, person names), requirements are normative for SLDF
only insofar as implemented; SuperUnicode replacement does not change CLDR
semantics unless a phase explicitly says so.

Phase 1 (Core, §10) adds a compiled locale-identity layer — canonical
identifiers, metadata, aliases, inheritance, matching, and registration — while
leaving the binary formatting blocks of §2 unchanged. The Core layer is also
compiled from XML offline; both layers obey the same zero-allocation runtime
contract.

Phase 2 (General, §11) adds a separate compiled General module — localized
display names, locale display-name formatting, layout, measurement systems,
exemplars, delimiters, list patterns, units/preferences, annotations, and
context-capitalization *requests* — keyed by Core tags and inherited through
the Core parent chain. Segmentation, grammatical features, locale transforms,
and full CLDR Part 2 are explicitly **not** claimed; see §11.5.

Phase 3 (Numbers, §12) adds a separate compiled Numbers module — sparse
per-locale numbering-system symbols, digits, inherited patterns, grouping,
currency display data, basic formatting, plural categories, and validation.
Full CLDR Part 3 conformance is **not** claimed; see §12.5.

Phase 4 (Dates, §13) adds complete **Gregorian** calendar rendering — sparse
localized month/weekday names, eras, day periods, inherited full/long/medium/
short date/time patterns, extended CLDR Gregorian pattern fields, calendar
math, timezone-offset rendering, combined date-time, compact/cross-day
intervals, generated data, and validation. Non-Gregorian calendars and
CLDR-wide supplemental data are outside this module.

Phase 5 (Collation, §14) adds generated locale + collation-type registration,
sparse inherited SUCA options, locale/type selection, deterministic sort keys,
and collation comparison. Full CLDR collation-rule tailoring is not claimed.

Phase 6 (Supplemental, §15) adds generated CLDR `likelySubtags` + `weekData`
(+ `weekOfPreference`) + numbering-system metadata, canonical normalization,
exact lookup, component truncation + inheritance matching, week-data
territory/locale lookup, registry validation, and deterministic C emission.
Other CLDR supplemental facets are not implied.

Phase 7 (Keyboards, §16) adds generated immutable keyboard + key-mapping data,
locale + keyboard inheritance, base + shift layer key output in SuperUnicode,
canonicalization, registry validation, + deterministic C emission. Full CLDR
Keyboards coverage + runtime input semantics are not claimed.

Phase 8 (Person Names, §17) adds generated CLDR `en` + `ja` + `de` + `fr` + `ko` + `es` + root name patterns,
`givenFirst` / `surnameFirst`, `long` / `medium` / `short`, `referring` /
`addressing` / `monogram`, `formal` / `informal`, Core-parent inheritance,
supported field + modifier rendering in `sucs_ex_char_t`, XML + XSD + converter
+ generated C + validation + tests. Full CLDR PersonNames is not claimed.

Phase 9 (MessageFormat, §18) adds generated immutable message-pattern data,
simple `{$name}` substitution, escaped braces + backslash, single-selector
`.match`, `*` + exact matching, `{{...}}`, inheritance + registry + validation,
SuperUnicode output + tests. Full CLDR MessageFormat 2.0 is not claimed.

### 1.3 Key architectural shifts

| Dimension | UTS #35 LDML (user-space) | SUTS-003 SLDF (kernel) |
|-----------|---------------------------|------------------------|
| Representation | XML markup parsed into heap object trees | XML compiled offline into fixed-size C structs in read-only memory |
| Allocation | Dynamic patterns, fallback chains, caches built on the fly | Zero; static table + fixed index, no heap |
| Scope | Application runtimes, editors, browsers | Kernel primitive: microkernel, loggers, terminal drivers |
| Lookup | Resource-bundle resolution, often dynamic | RCCR subtag → FNV-1a → fixed open-addressing probe, O(1) |
| Selection | BCP 47 language-range matching (multi-pass) | Exact normalized key for formatting; Core adds a deterministic best match |
| Fallback | Chains of locales/templates merged at run time | Explicit formatting blocks; Core inheritance is resolved offline with root as the final match |

### 1.4 Terminology and cross-references

SLDF reuses the SuperUnicode architecture documents, numbered as they exist in
this repository:

| SLDF concept | Authoritative document |
|--------------|------------------------|
| Directional scope / RTL layout | **SUAS-001 (SDF)** — Structural Directional Framing |
| Script identification | **SUAS-005 (SSP)** — System Script Property |
| Search-space separators and symbols (SUCS) | **SUTR-0 (SUCS Core)** — three-space layout |
| Collation and implicit weights | **SUTS-001 (SUCA)** — SuperUnicode Collation Algorithm |
| RNUR neography registry, property tiers | **SUTR-8 (SUCPM)** — the character property model |
| Neography carve-out and plugins | **SUTR-5 (Plugin Lifecycle)** |
| Native Math ExtSUCS space | **SUTR-9 (SUMNLS)** |
| Conformance model and zero-allocation mandate | **SUTR-10 (SUCM)** |

> Earlier drafts of this text numbered the document **SUTS-004**. It is
> renumbered **SUTS-003**, the third SUTS after SUCA and SRE, and titled *System
> Locale Data & Formatting*. The sketch identifier `SLDF_SPEC_ID` becomes
> `SUTS_SLDF_SPEC_ID`; the library and function names (`suts_sldf.h`, `sldf_*`)
> are unchanged.

### 1.5 Conformance

A conforming SLDF implementation MUST:

1. represent locale data as immutable, fixed-size structures reachable directly
   from identifiers, with **no heap allocation** on any lookup path;
2. resolve an RCCR subtag to its locale block in **O(1) expected time** by a
   bounded probe of a fixed-size index, not by a linear scan of the table;
3. normalize the query subtag before comparison (case folding and hyphen
   normalization), so lookup is case-insensitive;
4. keep the locale identifiers unique under the normalization of §3.2; and
5. confine all codepoints it stores as separators or symbols to the SUCS space,
   excluding SCP markers, trap slots, and the Sentinel (§4.4).

### 1.6 SLDF conformance levels

| Level | Name | Requires |
|-------|------|----------|
| L0 | Kernel Core | numeric, temporal, and collation domains for the Bridge plane; zero-allocation O(1) resolution |
| L1 | Bridge & Neography | L0 plus RNUR-plane conlang locales and the plane mapping of §5 |
| L2 | Plugin & ExtSUCS | L1 plus locale blocks sourced from a mounted plugin over the ExtSUCS space |

## 2. The binary locale schema

### 2.1 The locale block

A locale is one `sldf_locale_t` block. It carries its RCCR subtag, the three
formatting domains, and a small set of hints (direction, script) drawn from
sibling architecture standards:

```c
typedef struct {
    char                   tag_key[SUTS_SLDF_MAX_TAG_LEN]; /* RCCR subtag, NUL-terminated */
    sldf_numeric_format_t  numeric;
    sldf_temporal_format_t temporal;
    uint32_t               collation_base_offset;
    uint8_t                collation_plane;   /* suts_sldf_plane_t */
    uint8_t                is_rtl;            /* 1 = RTL script (SDF hint) */
    uint8_t                script;            /* SSP script-id hint (opaque) */
    uint8_t                reserved;
} sldf_locale_t;
```

`tag_key` is at most `SUTS_SLDF_MAX_TAG_LEN` (16) bytes including the
terminator. The hint fields are advisory: `is_rtl` seeds SDF (§References,
SUAS-001) and `script` seeds SSP (SUAS-005); neither changes the formatting
data. `reserved` is zero and MUST be ignored by readers.

All separators and symbols are `sucs_ex_char_t` (64-bit) codepoints, never
`char`. This is the central SLDF deviation from a byte-oriented LDML profile: a
decimal separator of U+066B (Arabic decimal separator), a grouping separator of
U+202F (narrow no-break space), or an RNUR neography glyph survives intact,
whereas a `char` field would truncate or misinterpret it.

### 2.2 Numeric formatting domain

The numeric domain is `sldf_numeric_format_t`. It fixes the decimal point, the
grouping separator and sizes, the currency symbol and its placement, and the
negative-sign placement.

| Field | Meaning |
|-------|---------|
| `decimal_separator` | Decimal point, e.g. U+002E or U+002C |
| `grouping_separator` | Thousands separator, e.g. U+002C, U+202F, or U+066C |
| `grouping_primary` | Digits in the first (rightmost) group; usually 3 |
| `grouping_secondary` | Digits in later groups; `0` means "same as primary" |
| `currency_symbol[]` | Fixed codepoint array, terminated by 0 |
| `currency_symbol_length` | Meaningful codepoints, excluding the terminator |
| `currency_position` | `SUTS_SLDF_AFFIX_PREFIX` or `SUTS_SLDF_AFFIX_SUFFIX` |
| `currency_space` | 1 when a significant space sits between symbol and number |
| `minus_sign` | Negative sign, e.g. U+002D or U+2212 (minus sign) |
| `minus_position` | `SUTS_SLDF_AFFIX_PREFIX` or `SUTS_SLDF_AFFIX_SUFFIX` |
| `negative_parenthesized` | 1 for accounting style, e.g. `(1,234)` |

`grouping_secondary` expresses the group sizes that differ from the default of
three. A value of `2` yields Indian lakh/crore grouping (`12,34,567`); a value of
`0` disables the change (every group is `grouping_primary`).

### 2.3 Temporal formatting domain

The temporal domain is `sldf_temporal_format_t`. It stores an **order vector**
rather than a formatted pattern string: the order vector names which component
leads, and the separators and the 24-hour flag complete the pattern without
storing a pattern string at all.

| Field | Meaning |
|-------|---------|
| `date_order` | `SUTS_SLDF_DATE_YMD`, `..._MDY`, or `..._DMY` |
| `date_separator` | e.g. U+002F, U+002D, U+002E |
| `time_separator` | e.g. U+003A |
| `use_24_hour` | 1 = 24-hour cycle, 0 = 12-hour cycle |
| `first_day_of_week` | 0 = Sunday … 6 = Saturday |
| `weekend_start`, `weekend_end` | The two weekend days, same index |
| `long_month_name` | 1 = long month form, 0 = numeric |

### 2.4 Collation indexing domain

SLDF does **not** define a collation algorithm; SUCA (SUTS-001) does. SLDF
supplies each locale's **collation base**: the offset at which the locale's
primary weights begin, mapped onto the 31-bit SuperUnicode address space or the
RNUR neography plane. A collator seeds its implicit weights from this base, so
two locales sort unassigned and native codepoints consistently without a
per-locale weight table.

The base is computed in O(1) as `seed(collation_plane) + collation_base_offset`:

| Plane | Seed |
|-------|------|
| Bridge | `0x00000000` |
| SCP | `0x00110000` |
| Native | `0x00120000` |
| RNUR | `0x00160000` |

A Bridge-plane locale with offset `0x0100` has base `0x00000100`; an RNUR-plane
locale with the same offset has base `0x00160100`.

## 3. RCCR subtag integration

### 3.1 The RCCR subtag key

SLDF selects a locale by its **RCCR subtag**: a BCP 47-style language tag such
as `en-US`, `zh-Hans-CN`, or a registered conlang code such as `lumer` or
`kupon`. RCCR is a *code* registry for language and script identification; it
allocates no codepoints and contributes no entries to the character namespace.
The subtag is purely the key that selects a block.

Selection is **exact**: SLDF does not perform BCP 47 language-range matching,
because range matching is a multi-pass, potentially allocating procedure. A
query either names a block that exists or resolves to nothing; the caller
chooses any desired fallback explicitly, one exact lookup at a time.

### 3.2 Normalization and the FNV-1a hash

Before hashing or comparison, a subtag is normalized:

1. ASCII letters A–Z are folded to a–z;
2. only `[a-z0-9-]` bytes are retained; any other byte makes the tag malformed;
3. the key is at most `SUTS_SLDF_MAX_TAG_LEN - 1` (15) bytes.

A well-formed RCCR subtag additionally begins with a letter, contains no
leading, trailing, or doubled HYPHEN-MINUS, and has no subtag longer than eight
bytes. Region subtags MAY begin with a digit (for example `es-419`).

The index key is the **FNV-1a 32-bit** hash of the normalized bytes, with offset
basis `2166136261` and prime `16777619`:

```c
h = 2166136261u;
for each normalized byte b:
    h ^= (uint8_t)b;
    h *= 16777619u;
```

Normalization makes lookup case-insensitive: `en-US` and `EN-us` normalize to
the same key and hash. Two locale tags are equal (SLDF-R2) when their normalized
forms are byte-for-byte equal.

### 3.3 Natural languages and conlang locales

The registry holds two kinds of block:

* **Natural-language locales** (Bridge plane) — `en-US`, `de-DE`, `ja-JP`, and
  so on — whose separators and symbols are Unicode Bridge codepoints.
* **Conlang locales** (RNUR plane) — registered conlang codes such as `lumer`
  and `kupon` — whose separators, symbols, and signs are RNUR neography
  codepoints in `0x00160000–0x0016FFFF`. These are the same codes that the RNUR
  registry (SUTR-8) uses for naming neography compound glyphs.

## 4. The registry and O(1) resolution

### 4.1 The static table

The registry is a static array of `sldf_locale_t` blocks, immutable and
read-only, with capacity `SUTS_SLDF_REGISTRY_CAPACITY` (64). The curated
reference table holds 15 blocks (Annex A). Extending the table is a
bridge-data update — a minor revision — and never changes the API or the
lookup complexity.

### 4.2 The open-addressing index

The table is indexed once into a fixed array of `SUTS_SLDF_INDEX_SIZE` (128)
slots. Each slot records whether it is occupied and, if so, the table index of
its block. The index is built by hashing each block's normalized `tag_key` and
placing it at `hash & (128 - 1)` with linear probing. A resolve hashes the
normalized query and probes until it finds a matching block or an empty slot.

The index is built lazily on the first resolve if `sldf_init_registry` has not
been called, and it is **idempotent**. It never grows at run time. Because
`SUTS_SLDF_REGISTRY_CAPACITY` (64) is half of `SUTS_SLDF_INDEX_SIZE` (128), the
load factor stays below 1 and a probe terminates.

### 4.3 Complexity

| Operation | Cost |
|-----------|------|
| `sldf_init_registry` | O(n) once, n ≤ 64; no allocation |
| `sldf_resolve_locale` | O(1) expected (bounded probes); no allocation |
| `sldf_locale_count` / `sldf_locale_at` | O(1) |
| `sldf_tag_hash` / `sldf_is_valid_tag` / `sldf_tags_equal` | O(len), len ≤ 15 |
| `sldf_plane_of` / `sldf_collation_base` | O(1) |

### 4.4 SCP invariance and trap exclusion

A codepoint stored as a separator, symbol, or sign MUST lie inside the SUCS
space and MUST NOT be:

* a System Control Plane marker in `0x00110000–0x0011FFFF`, which is out-of-band
  control data and never part of formatted output;
* a trap slot in `0x7FFFFFF0–0x7FFFFFFE`; or
* the Sentinel `0x7FFFFFFF`.

This is the SLDF form of the SuperUnicode SCP invariance: the control plane
carries directives, not glyphs, so it can never appear in a formatting symbol.

## 5. Zone and plane mapping

`sldf_plane_of` classifies a codepoint into its address-space plane in O(1),
using the boundaries of SUTR-0:

| Plane | Range | Notes |
|-------|-------|-------|
| Bridge | `0x00000000-0x0010FFFF` | Unicode numeric positions; assignments SUVMP-versioned |
| SCP | `0x00110000–0x0011FFFF` | system directives |
| Native | `0x00120000–0x7FFFFFEF` | native allocations |
| RNUR | `0x00160000–0x0016FFFF` | neography carve-out (inside Native) |
| Trap | `0x7FFFFFF0–0x7FFFFFFE` | 15 unallocatable slots |
| Sentinel | `0x7FFFFFFF` | end-of-space marker |
| ExtSUCS | `> 0x7FFFFFFF` | unbounded plugin space |

The RNUR range is tested before the Native range, because it is carved out of
it.

## 6. Reference implementation

The reference implementation ships as two freestanding, zero-allocation C99
modules registered in the `suts_static` library:

* `include/suts/suts_sldf.h` + `src/suts/suts_sldf.c` — the binary formatting
  blocks and the legacy O(1) RCCR resolver described in §2–§5;
* `include/suts/suts_sldf_core.h` + `src/suts/suts_sldf_core.c` — the Phase 1
  Core locale registry described in §10, linked against the generated data in
  `src/suts/generated/`.

### 6.1 Header `suts_sldf.h`

```c
#define SUTS_SLDF_SPEC_ID        "SUTS-003"
#define SUTS_SLDF_SPEC_TITLE     "System Locale Data & Formatting Specification"
#define SUTS_SLDF_VERSION_MAJOR  1
#define SUTS_SLDF_VERSION_MINOR  0
#define SUTS_SLDF_VERSION_PATCH  0

#define SUTS_SLDF_MAX_TAG_LEN       16u
#define SUTS_SLDF_MAX_SYMBOL_LEN    8u
#define SUTS_SLDF_REGISTRY_CAPACITY 64u
#define SUTS_SLDF_INDEX_SIZE        128u
```

### 6.2 API

| Function | Purpose |
|----------|---------|
| `sldf_version_string()` | version string |
| `sldf_init_registry()` | build the index once; idempotent, allocation-free |
| `sldf_resolve_locale(tag)` | resolve an RCCR subtag to its block in O(1), or NULL |
| `sldf_locale_count()` | number of registered blocks |
| `sldf_locale_at(i)` | stable pointer to block `i`, or NULL |
| `sldf_tag_hash(tag)` | FNV-1a 32-bit hash of the normalized subtag |
| `sldf_is_valid_tag(tag)` | RCCR subtag well-formedness |
| `sldf_tags_equal(a, b)` | case-insensitive, hyphen-normalized equality |
| `sldf_plane_of(cp)` | address-space plane of a codepoint |
| `sldf_collation_base(locale)` | the locale's collation seed |

The Phase 1 Core API in `suts_sldf_core.h` is additive:

| Function | Purpose |
|----------|---------|
| `sldf_locale_id_valid(tag)` | validate a BCP 47-style SLDF identifier |
| `sldf_locale_id_parse(tag, id)` | parse into canonical subtag fields |
| `sldf_locale_id_format(id, buf, cap)` | format fields deterministically |
| `sldf_locale_canonicalize(tag, buf, cap)` | `_`→`-`, case + component canonicalization + aliases; `sldf_locale_id_parse` itself remains strict |
| `sldf_locale_parent_tag(tag, buf, cap)` | immediate structural parent (canonicalizes `_`/case/aliases first) |
| `sldf_locale_is_ancestor(anc, desc)` | canonical ancestor-or-equal check via truncation chain |
| `sldf_locale_registry_count()` | number of compiled Core records |
| `sldf_locale_record_at(i)` | stable record pointer, sorted by tag |
| `sldf_locale_lookup(tag)` | O(1) exact/alias lookup |
| `sldf_locale_best_match(tag)` | deterministic closest record, root fallback |
| `sldf_locale_match(desired, avail, n)` | best index in a caller array |
| `sldf_locale_parent_record(rec)` | immediate parent record |
| `sldf_locale_formatting(rec)` | bridge to the legacy formatting block |
| `sldf_locale_resolve_formatting(tag)` | inherited formatting block |
| `sldf_locale_registry_validate(out)` | run-time consistency check |
| `sldf_locale_data_version()` / `sldf_locale_schema_version()` | dataset version strings |

### 6.3 Worked examples

| Subtask | Result |
|---------|--------|
| `sldf_resolve_locale("en-US")` | block with decimal `.`, grouping `,`, `$` prefix |
| `sldf_resolve_locale("DE-de")` | the `de-DE` block (case-insensitive) |
| `sldf_resolve_locale("de-DE")` decimal | `,` (U+002C), grouping `.` (U+002E) |
| `sldf_resolve_locale("fr-FR")` grouping | U+202F narrow no-break space |
| `sldf_resolve_locale("hi-IN")` grouping | primary 3, secondary 2 (lakh/crore) |
| `sldf_resolve_locale("ar-EG")` decimal | U+066B, RTL hint set |
| `sldf_resolve_locale("lumer")` plane | RNUR; separators in `0x001600xx` |
| `sldf_resolve_locale("xx-YY")` | NULL (no such block) |
| `sldf_collation_base(sldf_resolve_locale("kupon"))` | `0x00160200` |

Phase 1 Core examples:

| Subtask | Result |
|---------|--------|
| `sldf_locale_canonicalize("IW-il")` | `"he-IL"` (alias resolved) |
| `sldf_locale_parent_tag("de-DE-1901")` | `"de-DE"` |
| `sldf_locale_lookup("de-AT")` | NULL (not a compiled record) |
| `sldf_locale_best_match("de-AT")` | the `de` record |
| `sldf_locale_resolve_formatting("de-AT")` | the legacy `de-DE` block |
| `sldf_locale_best_match("xx-YY")` | the `root` record |
| `sldf_locale_registry_validate(NULL)` | `SUTS_SLDF_OK` |

## 7. Testing

The reference module is covered by `tests/test_suts_sldf.c`, which exercises the
version, the tag helpers, the registry and enumeration, O(1) resolution
(including the case-insensitive and miss paths), all three formatting domains,
the RTL hints, the plane mapping, and the collation seeds.

Phase 1 Core is covered by `tests/test_suts_sldf_core.c`, which exercises
identifier validation/parsing/formatting, canonicalization and aliases,
structural parents, registry ordering, exact and best-match lookup, caller-side
matching, parent records, the formatting bridge, metadata inheritance, and the
run-time consistency check. `ctest` also runs `sldf-xmlc --check`, which
recompiles the XML datasets in memory and fails if any checked-in generated file
is stale. Both tests are included in the unified header-coexistence harness
(`unified/test_unified.c`), which compiles every module header in one
translation unit.

## 8. Stability and versioning

* The `SLDF` identifiers, the `sldf_locale_t` layout, and the API are stable.
* Additive fields are appended before `reserved` or replace it in a minor
  revision; a reader ignores a field it does not know.
* The curated table may grow in a minor revision; the order of existing blocks
  is stable, and no tag is reused for a different locale.
* Removing or re-pointing a tag is a major revision and is avoided.

## 9. Conformance requirements

An implementation claims SLDF L0 when it provides the Bridge-plane numeric,
temporal, and collation domains with zero-allocation O(1) resolution. L1 adds
the RNUR plane and the plane mapping of §5. L2 adds plugin-sourced blocks over
ExtSUCS. In every level, `sldf_resolve_locale` MUST return a stable pointer to
read-only memory, and no lookup path may allocate.

### 9.1 Compliance matrix (reference implementation)

| Requirement | Reference status |
|-------------|------------------|
| Binary, fixed-size locale blocks | Yes |
| Zero heap allocation on any path | Yes |
| O(1) expected RCCR-subtag resolution | Yes |
| Case-insensitive, hyphen-normalized keys | Yes |
| Numeric, temporal, and collation domains | Yes |
| RNUR-plane conlang locales and plane mapping | Yes |
| SCP-invariant separators/symbols | Yes |
| ExtSUCS compatibility (64-bit fast path) | Yes |

---

## 10. Phase 1 — Core locale data

Phase 1 implements the **locale identity and registration layer** that later
formatting phases will address by canonical identifier. It does not add new
numeric, temporal, or collation fields; those remain the binary blocks of §2.
The phase is compiled from XML on the build host and is immutable at run time.

### 10.1 Data organization

```text
data/sldf/
  schema/
    sldf-core-1.0.xsd      # Phase 1 XML schema
  core/
    root.xml               # root locale and inherited defaults
    en.xml de.xml ...      # language + regional Core records
```

Only implemented phases have directories. Future phases add sibling schema and
data directories; they do not create empty placeholders now.

### 10.2 Core XML vocabulary

The core namespace is `urn:superunicode:sldf:core:1.0`. The document element is
`sldf-dataset` with required `schema-version` and `data-version` attributes.

| Element | Attributes | Meaning |
|---------|------------|---------|
| `locale` | `id`, optional `parent` | one compiled locale record |
| `identity` | `language`, optional `script`, `territory`, `variants` | explicit canonical identity; required for every non-root locale |
| `meta` | `key`, `value` | locally declared metadata, inherited by descendants |
| `override` | `key`, `value` | explicit replacement of an inherited value |
| `alias` | `tag` | alternate identifier resolving to this record |

Both `meta` and `override` write the same local metadata slot; `override` is the
explicit form used when the value differs from the parent and documents that
intent. A later declaration of the same key in one locale replaces the earlier
one. The compiler resolves the parent chain once, so the generated record holds
the effective value and the runtime performs no metadata walk.

Phase 1 metadata keys are `status` (`regular`, `deprecated`, `grandfathered`,
`private-use`), `source` (`reference`, `conlang`, `plugin`), and `formatting`
(the legacy formatting tag). An absent `parent` means `root`. The root locale
is the only record permitted to omit `identity`; it must not declare a parent,
an alias, or an `<identity>` element. Formatting values must name a block that
exists in the legacy formatting table.

The identifier grammar is the RCCR/BCP 47 subset
`language[-Script][-Territory][-variant]*`, with 2–8 letter languages, 4-letter
scripts, 2-letter or 3-digit territories, and at most three variants. Tags are
canonicalized to lower-case language and variants, title-case script, and
upper-case territory; variants are sorted. Extensions, private-use singletons,
and grandfathered tags are rejected in Phase 1.

### 10.3 Offline compiler `sldf-xmlc`

`tools/sldf_xmlc.c` is a host-side compiler. It contains a strict, small XML
reader (no DTDs, external entities, or CDATA), validates the schema shape and
attributes itself, checks identifiers, aliases, metadata values, parent links,
and cycles, resolves inherited metadata and formatting tags, and emits
deterministic C. A formatting reference is resolved against the linked legacy
block table, so a dataset cannot name a block the runtime does not ship. Input
files and records are sorted before emission, so the output is a pure function
of the validated data model.

```text
sldf-xmlc -o src/suts/generated data/sldf
sldf-xmlc --check -o src/suts/generated data/sldf
cmake --build build --target sldf-generate    # same as the first command
```

`--check` regenerates in memory and fails if the checked-in output is stale.
The compiler is a normal host executable (`sldf-xmlc`) and is never linked into
the freestanding runtime. `ctest` runs the `--check` form as
`test_sldf_xmlc_generated`, plus four negative fixtures under
`tests/sldf_xmlc/invalid/` that must be rejected: an unknown parent, an alias
that collides with a canonical tag, an unknown formatting reference, and an
alias on the root locale.

### 10.4 Generated C data

The compiler emits `src/suts/generated/suts_sldf_core_data.h` and
`suts_sldf_core_data.c`. Both are checked in so a runtime build needs no XML
parser. The generated interface is:

```c
typedef struct {
    const sldf_locale_record_t* records;   /* sorted by canonical tag */
    size_t                      record_count;
    const uint16_t*             index;     /* FNV-1a open addressing  */
    size_t                      index_size;
    const char*                 schema_version;
    const char*                 data_version;
} sldf_core_generated_t;

extern const sldf_core_generated_t suts_sldf_core_generated;
```

Records are emitted in byte-wise ascending canonical-tag order. The index is a
power-of-two open-addressing table whose slots hold 16-bit record indices
(`0xFFFF` is empty). Canonical tags and aliases share the index, so alias
resolution is the same O(1) probe as tag resolution. All strings are read-only
string literals.

### 10.5 Runtime integration

`sldf_locale_record_t` is the immutable Core record. Each record carries its
canonical tag, parent tag and index, parsed identity, `status`, `source`,
`depth`, aliases, and an optional `formatting_tag`. `sldf_locale_formatting()`
bridges into the existing legacy table through `sldf_resolve_locale()`, so the
numeric, temporal, and collation blocks keep their original ABI and data.

Inheritance is resolved **offline**: the compiler walks the parent chain and
stores each record's effective status, source, and formatting tag. At run time:

* `sldf_locale_canonicalize()` parses, formats, and resolves aliases;
* `sldf_locale_parent_tag()` applies the structural truncation rule (drop the
  last variant, then territory, then script, then language to reach `root`);
* `sldf_locale_best_match()` tries an exact/alias hit, then selects the closest
  registered record by a deterministic score, with `root` as the final fallback;
* `sldf_locale_match()` applies the same score to a caller-supplied array;
* `sldf_locale_registry_validate()` rechecks tags, parsed identity fields,
  record order, uniqueness, parent links, cycles, depths, aliases, index
  entries, and every formatting reference.

The legacy exact-match API (`sldf_resolve_locale`) is unchanged.

### 10.6 Phase status and limits

| Area | Status |
|------|--------|
| Locale/language identifiers and canonicalization | Completed for the Phase 1 subset |
| Identity, metadata, aliases, overrides | Completed |
| Inheritance and structural fallback | Completed |
| Exact lookup, best match, caller-side matching | Completed |
| Registration and consistency checking | Completed |
| XML schema, data, compiler, generated C | Completed |
| Tests and regression verification | Completed |
| Script/territory inference (likely subtags) | Deferred to a later phase |
| CLDR supplemental parent-locale overrides | Deferred; not implemented |
| Extensions, private use, grandfathered tags | Unsupported in Phase 1 by design |
| Numeric/date/collation data from XML | Deferred to later phases |
| CLDR / UTS #35 data compatibility | Not claimed; the XML vocabulary is SLDF-specific |

Shipped Core facets intentionally use short identifiers (for example `en-US`,
`ar-EG`, `zh-CN`) so every record can bridge to the legacy formatting block.
The identifier layer accepts explicit script subtags, but the shipped dataset
does not add them where the legacy tag omits them.

---

## Annex A — Curated registry contents

The reference table holds these blocks. Conlang locales are marked (RNUR).

| Tag | Plane | Decimal | Grouping | Date order | Currency |
|-----|-------|---------|----------|------------|----------|
| `en-US` | Bridge | `.` | `,` (3,3) | MDY, 12h | `$` prefix |
| `en-GB` | Bridge | `.` | `,` (3,3) | DMY, 24h | `£` prefix |
| `de-DE` | Bridge | `,` | `.` (3,3) | DMY, 24h | `€` suffix |
| `fr-FR` | Bridge | `,` | U+202F (3,3) | DMY, 24h | `€` suffix |
| `es-ES` | Bridge | `,` | `.` (3,3) | DMY, 24h | `€` suffix |
| `it-IT` | Bridge | `,` | `.` (3,3) | DMY, 24h | `€` suffix |
| `ru-RU` | Bridge | `,` | U+00A0 (3,3) | DMY, 24h | `₽` suffix |
| `zh-CN` | Bridge | `.` | `,` (3,3) | YMD, 24h | `¥` prefix |
| `ja-JP` | Bridge | `.` | `,` (3,3) | YMD, 24h | `¥` prefix |
| `hi-IN` | Bridge | `.` | `,` (3,2) | DMY, 12h | `₹` prefix |
| `ar-EG` | Bridge | U+066B | U+066C (3,3) | DMY, 12h | `ج.م` suffix |
| `he-IL` | Bridge | `.` | `,` (3,3) | DMY, 24h | `₪` prefix |
| `th-TH` | Bridge | `.` | `,` (3,3) | DMY, 24h | `฿` prefix |
| `lumer` (RNUR) | RNUR | `0x160010` | `0x160011` (3,0) | YMD, 24h | `0x160020` prefix |
| `kupon` (RNUR) | RNUR | `0x160012` | `0x160013` (3,2) | DMY, 12h | `0x160021 0x160022` suffix |

The Phase 1 Core registry adds a language-level parent record for each language
above (for example `en`, `de`, `ar`) plus the `root` record. A language record
supplies the inherited formatting tag for regional variants that do not define
their own block: `de` points at the `de-DE` block. The legacy table itself is
unchanged.

---

## 11. Phase 2 — General locale data

Phase 2 adds a **separate General module** (`suts_sldf_general`) in
`include/suts/suts_sldf_general.h`, `src/suts/suts_sldf_general.c`, and
generated data in `src/suts/generated/suts_sldf_general_data.{c,h}`. General
data is *not* folded into Core. It uses its own XML namespace
(`urn:superunicode:sldf:general:1.0`), its own XSD
(`data/sldf/schema/sldf-general-1.0.xsd`), and its own XML directory
(`data/sldf/general/`). The Phase 1 Core contracts, generated data, and
formatting ABI are unchanged.

### 11.1 Data organization

```text
data/sldf/
  schema/
    sldf-general-1.0.xsd      # Phase 2 XML schema
    sldf-core-1.0.xsd         # Phase 1 XML schema
  core/                       # Phase 1 Core locale identity
  general/                    # Phase 2 General, sparse per locale
    root.xml en.xml de.xml ... # keyed by a Core tag
```

General XML documents are offline build-host sources. The runtime neither
parses XML nor reads files. No empty directories are created for phases that
are not implemented.

### 11.2 XML vocabulary

The document element is `sldf-dataset` (namespace
`urn:superunicode:sldf:general:1.0`) with required `schema-version` and
`data-version` attributes (1.0 / 1.0 here) and an optional `generator`
attribute. Every `<locale>` has `id`, a canonical Phase 1 Core tag; `root`,
`en`, `de`, `fr`, `ja`, `ar`, `he`, `zh`, `en-US`, ... are valid keys *when
they name a compiled Core locale*. The compiler rejects a General record for an
unknown Core locale. Data is sparse: a locale declares only facets it adds;
every other facet is inherited through the Core parent chain.

| Element | Attributes | Meaning |
|---------|------------|---------|
| `names` | (none) | localized display names |
| `language` / `script` / `territory` / `variant` | `code`, `name` | display name for a canonical component code |
| `locale-pattern` | `value` | `{0}` + `{1}` locale composition pattern |
| `script-pattern` | `value` | `{0}` + `{1}` script composition pattern |
| `territory-pattern` | `value` | `{0}` + `{1}` territory composition pattern |
| `variant-pattern` | `value` | `{0}` + `{1}` variant composition pattern |
| `layout` | `text-direction`, `orientation` | `ltr`/`rtl`; `horizontal`/`vertical` |
| `measurement` | `system` | `metric`, `us`, or `uk` |
| `exemplar` | `type`, `characters` | `main`/`auxiliary`/`punctuation`/`numbers`/`index`; space-separated `U+XXXX` codepoints |
| `delimiters` | `start`, `end`, `alternate-start`, `alternate-end`, `list-separator` | localized quotation marks and list separator |
| `list-patterns` | `start`, `middle`, `end` | `{0}` + `{1}` list-joining patterns |
| `unit` | `code`, `name`, optional `pattern` | localized unit name; `pattern` places a number with `{0}` |
| `unit-preference` | `category`, `unit` | category-to-unit default |
| `annotation` | `codepoint`, `label` | character label keyed by `U+XXXX` |
| `context` | `type`, `transform` | `ui-list-or-menu` or `stand-alone`; `none`, `titlecase`, `uppercase`, `lowercase` |

The XSD validates element shapes; `sldf-xmlc` independently validates
attributes, enums, duplicates, codepoints, exemplar ordering, references, and
sparse-key rules. All arrays are emitted sorted; output is deterministic.

### 11.3 Offline compilation and generated C

`sldf-xmlc` dispatches by root namespace. Core documents emit
`suts_sldf_core_data.{c,h}`; General documents emit
`suts_sldf_general_data.{c,h}`. `sldf-generate`, `sldf-xmlc`, `--check`, and
`test_sldf_xmlc_generated` cover both. The generated table is an array of
`sldf_general_record_t`, a power-of-two FNV-1a index over canonical tags,
schema/data version strings, and read-only per-record arrays for names,
exemplars, units, preferences, annotations, delimiters, and list patterns.
Facets absent from a record are NULL/zero; inheritance is resolved at lookup
time, not baked in, so adding a sparse regional record overrides only the
facets it declares.

```c
typedef struct { /* sldf_general_generated_t */
    const sldf_general_record_t* records;
    size_t                       record_count;
    const uint16_t*              index;
    size_t                       index_size;
    const char*                  schema_version;
    const char*                  data_version;
} sldf_general_generated_t;

extern const sldf_general_generated_t suts_sldf_general_generated;
```

### 11.4 Runtime API

Freestanding C99; no allocation; no XML; no file access; `sucs_ex_char_t` is
not altered. Source-encoding note: all General strings are read-only UTF-8.

- **Registry**: `sldf_general_registry_count`, `sldf_general_record_at`,
  `sldf_general_record`, `sldf_general_version_string`,
  `sldf_general_data_version`, `sldf_general_schema_version`.
- **Display names**: `sldf_general_name_entry`, `sldf_general_display_name`
  (language/script/territory/variant kinds), `sldf_general_locale_pattern`,
  `sldf_general_script_pattern`, `sldf_general_territory_pattern`,
  `sldf_general_variant_pattern`, and
  `sldf_general_format_locale(display_locale, target_locale, out, cap)`, which
  composes a localized name for any structurally valid target tag, e.g.
  `sldf_general_format_locale("en", "de-DE", buf, sizeof(buf))` →
  `German (Germany)`. A registered alias (`iw`, `iw-IL`) or truncation parent
  (`de-AT` → `de`) still inherits.
- **Layout / measurement**: `sldf_general_text_direction`,
  `sldf_general_line_orientation`, `sldf_general_measurement_system`.
- **Exemplars**: `sldf_general_exemplar`, `sldf_general_exemplar_contains`
  (sorted `sucs_ex_char_t` arrays; binary search).
- **Delimiters / lists**: `sldf_general_delimiters`, `sldf_general_list_patterns`,
  `sldf_general_list_join`. List joining needs no scratch heap. The patterns
  have `{0}` (accumulated value) and `{1}` (next item); `start` joins the
  first two when more items follow, `middle` joins interior items, `end` joins
  the last; a two-item list uses `end`. 1-item lists are copied; 0-item lists
  yield `""`. Returns `OK`, `INVALID_ARG`, `NOT_FOUND`, `OVERFLOW`.
- **Units**: `sldf_general_unit`, `sldf_general_unit_preference`.
- **Annotations / character labels**: `sldf_general_annotation`.
- **Context**: `sldf_general_context_transform` returns which capitalization
  *would* apply for a context; see limitations for what is not applied.
- **Consistency**: `sldf_general_registry_validate`.

**Inheritance**: `gen_core_anchor` (internal) canonicalizes and alias-resolves
`locale`; an unregistered structurally valid tag truncates variants, territory,
script, then language until a Core record is found, else `root`. Each facet
independently walks the Core parent chain
(`sldf_locale_parent_record`) returning the first record that declares it.
Unknown components (a display name, unit, annotation, ...) are *not* invented;
NULL means no inherited entry.

### 11.5 What Phase 2 includes, partially includes, defers, and does not

**Completed.**

- Localized display names for language, script, territory, and variant codes.
- Localized locale display-name composition (`sldf_general_format_locale`)
  with inherited `locale-pattern`, `script-pattern`, `territory-pattern`, and
  `variant-pattern`; components present in the target are rendered when a
  display name exists. Language-only targets render just the language name.
- Layout: text direction (`ltr`/`rtl`) and line orientation
  (`horizontal`/`vertical`); root supplies `ltr` + `horizontal`.
- Measurement system selection: `metric` / `us` / `uk`; root supplies `metric`.
- Character exemplars: `main`, `auxiliary`, `punctuation`, `numbers`, `index`
  as sorted `sucs_ex_char_t` sets; inherited.
- Delimiters: start/end, alternate start/end, list separator; inherited.
- List patterns: `start`/`middle`/`end` and `sldf_general_list_join`; inherited.
- Units: localized unit name + optional `{0}` pattern; inherited.
- Unit preferences: category → unit; inherited. (No numeric conversion.)
- Annotations: codepoint → label; inherited.
- Context transforms: `ui-list-or-menu`, `stand-alone`; `none`, `titlecase`,
  `uppercase`, `lowercase` *requests*; inherited.
- XSD, per-locale XML, generated C, runtime, tests, negative rejection tests,
  deterministic output, `--check` staleness.

**Partial.**

- Locale display names: only components (language, script, territory, first
  variant) that have inherited display names are rendered; CLDR display-name
  matching rules (e.g. replacing a subtag with its display name for unknown
  tags, alternate `menu`, `long`, `short`, `narrow`, `variant` names) are not
  implemented. `root` has no localized display name unless one is declared.
- List patterns: only `{0}`/`{1}` `start`/`middle`/`end`; CLDR `count`,
  keyword-specific (`zero`/`one`/`two`/`few`/`many`/`other`), `alt`, and
  list-type (`conjunction`/`disjunction`/`unit`) variants are deferred.
- Measurement units: names and `{0}` patterns only; CLDR unit formats,
  `per`, `coordinate`, `currency`, `compound`, `digital`, `displayName`
  variants, `unit-pattern` count variants, integer/fraction ranges, and unit
  display widths are deferred.
- Exemplars: bare sorted `U+XXXX` codepoint sets; CLDR UnicodeSet syntax
  (`[]`, ranges, escapes, `-`, `[[...]]`, auxiliary intervals) and exemplar
  clusters are deferred.
- Context capitalization: `sldf_general_apply_context_transform` applies the
  inherited transform kind with **ASCII-only** case mapping (titlecase =
  first ASCII letter of each word upper, rest lower). Unicode case mapping,
  locale-specific titlecase rules, and full CLDR `contextTransformUsage`
  coverage are deferred; the runtime is zero-allocation and has no Unicode
  casing tables.
- Annotations: character label only; CLDR `annotation` search `keywords`,
  `tts`, `CLDR`-style `symbol`, and emoji `derived` annotations are deferred.
- Layout: only direction + orientation; CLDR `inList`, `inText`, `characters`
  (`mirrored`, `numerals`, `lines`, `words`...), and `twoLevelNames` are
  deferred.

**Unsupported / deferred (not in Phase 2, no partial claims).**

- **Segmentation:** `sldf_general_segment_boundaries` delegates to the
  SuperUnicode **SUAS-006 STS** grapheme/word/sentence engine (no generated
  segmentation data, no `segmentation/` directory). Locale is validated but
  STS rules are not locale-tailored; CLDR `segmentation` rules/dictionaries/
  `segmentationTests` are not imported. Grammatical features and transforms
  below remain unimplemented.
- **Grammatical features** (CLDR `grammaticalFeatures`: case, gender, number,
  definiteness, plural, grammatical targets, inflections, `inflectionPatterns`):
  no XML, generated data, runtime API, or tests in this phase. No
  `grammaticalFeatures/` directory is created.
- Locale transforms (CLDR `transforms` / XML `Transforms`; transliteration,
  `tRule`, `variant`, `direction`, `alias`, CJK/Latin mapping, `in`/`out`)
  are **not** implemented. The only Phase 2 "transforms" supported are the
  context-capitalization enum values above; no transliteration tables, regex
  matching, or replacement engines are added.
- **CLDR compatibility is not claimed.** This phase implements a strict,
  smaller SLDF General subset; it does not read CLDR XML, does not implement
  CLDR alias/supplemental inheritance, does not perform CLDR pattern count
  selection, and does not run CLDR conformance tests.
- **Known limitations.** Data shipped is small (root + English + `en-US` +
  German + French + Japanese + Arabic + Hebrew + Chinese; names and samples
  are illustrative, not full CLDR coverage); `sldf_general_format_locale`
  renders all generated variants in canonical order; components with no
  generated display name are omitted rather than synthesized; list output returns
  `OVERFLOW` when `cap` is too small; `gen_stage_len` sizes patterns but the
  emitted value must still fit `cap`. Unknown `display_locale` yields
  `NOT_FOUND`; malformed `target_locale` yields `BAD_TAG`. Strings are UTF-8
  read-only literals; no `sucs_ex_char_t` widening/narrowing is added.
- Later phases do not add Phase 2 facets. Phase 7 adds a separate generated
  Keyboards module, not Phase 2 display names. Phase 8 adds a separate generated
  Person Names module. Phase 9 adds a separate generated MessageFormat module.
  Supplemental (Phase 6) currently covers generated CLDR `likelySubtags` +
  `weekData` only.

### 11.6 Negative tests

`tests/sldf_xmlc/invalid_general/` fixtures, each compiled with the Core
dataset, must be rejected: `unknown_general_locale`, `duplicate_general_name`,
`bad_exemplar_type`, `duplicate_general_locale`, `unknown_unit_preference`,
`bad_list_pattern`. Positive coverage:
`tests/test_suts_sldf_general.c`; `unified/test_unified.c` includes
`suts/suts_sldf_general.h`. (`sldf_general_registry_validate`.)

---

## 12. Phase 3 — Numbers

Phase 3 adds a **separate Numbers module** (`suts_sldf_numbers`) in
`include/suts/suts_sldf_numbers.h`, `src/suts/suts_sldf_numbers.c`, generated
`src/suts/generated/suts_sldf_numbers_data.{c,h}`, XML schema
`data/sldf/schema/sldf-numbers-1.0.xsd`, and sparse XML locales in
`data/sldf/numbers/`. Phase 1 Core, Phase 2 General, legacy `sldf_locale_t`
numeric fields, and their generated data are unchanged. Runtime output uses
**`sucs_ex_char_t`**, not narrow `char`, preserving SuperUnicode codepoints;
UTF-8 appears only in offline XML/generated read-only display strings.

### 12.1 XML vocabulary

Namespace `urn:superunicode:sldf:numbers:1.0`; document element `sldf-dataset`
with `schema-version="1.0"`, `data-version`, optional `generator`. `<locale>`
`id` must name a compiled Core tag. Data is sparse; each facet independently
inherits through the Core parent chain. `<system>` `id` selects a numbering
system inside the matching locale/system inheritance; `<default-system
value="latn"/>` selects a locale's default.

```xml
<locale id="de">
  <default-system value="latn"/>
  <system id="latn">
    <digits value="U+0030 ... U+0039"/>      <!-- exactly ten U+XXXX -->
    <symbols decimal="," group="." plus-sign="+" minus-sign="-"
             percent="%" per-mille="‰" infinity="∞" nan="NaN"/>
    <formats decimal="#,##0.###" percent="#,##0.##%" scientific="#E0"
             currency="¤ #,##0.00" currency-accounting="(¤ #,##0.00)"/>
    <grouping primary="3" secondary="3"/>
  </system>
  <currency code="EUR" symbol="€" name="Euro"/>
</locale>
```

Symbols accept raw UTF-8, a single codepoint, or `U+XXXX`. All attributes are
optional except `system id`, `digits value`, `currency code`, and complete
`grouping`. If `currency symbol`/`name` are absent, symbol falls back to the
currency code and name falls back to symbol. `formats` `decimal`, `percent`,
`scientific`, `currency`, `currency-accounting` inherit independently. Format
patterns use CLDR-shaped `#`, `0`, `,`, `.`, `;`, `%`, `‰`, `¤`, `E`; **not**
`{0}`. `¤`, `¤¤`, `¤¤¤` select symbol, code, name. A `;` separates positive
and negative patterns; negative input uses the negative half when present,
otherwise an inherited `minus-sign`. `%` scales by 100; `‰` scales by 1000.

### 12.2 Generated C and offline compilation

`sldf-xmlc` dispatches `sldf-dataset` by namespace; Numbers files are read only
on the build host. It validates shape, attributes, Core keys, duplicate locales
/ systems / currencies, exactly ten inadmissible-free codepoints (via `U+XXXX`
syntax), grouping ranges, required formatting placeholders, and
schema/data version agreement. It emits deterministic records sorted by Core
tag, number-system id, currency code; sorted symbols; read-only strings;
FNV-1a canonical-tag index; version metadata.

```c
typedef struct { /* sldf_numbers_generated_t */
    const sldf_number_record_t* records; size_t record_count;
    const uint16_t* index;               size_t index_size;
    const char* schema_version;          const char* data_version;
} sldf_numbers_generated_t;
extern const sldf_numbers_generated_t suts_sldf_numbers_generated;
```

The per-record type is `sldf_number_record_t`; per-system type is
`sldf_number_system_t`; `digits[10]`, symbols, patterns, grouping, and
`sldf_number_currency_t` are immutable. `sldf-generate`,
`test_sldf_xmlc_generated`, `sldf-xmlc`, and `--check` cover Core + General +
Numbers. Negative fixtures under `tests/sldf_xmlc/invalid_numbers/` reject
unknown Core keys, duplicate systems, bad digits, bad percent patterns, and
bad currencies. Regenerate/check:

```sh
sldf-xmlc -o src/suts/generated data/sldf
sldf-xmlc --check -o src/suts/generated data/sldf
```

### 12.3 Runtime API

Freestanding C99; no XML; no file access; no allocation; no binary floating
point; no `malloc`. Lookup: `sldf_numbers_record`, `sldf_numbers_record_at`,
`sldf_numbers_registry_count`, `sldf_numbers_version_string`,
`sldf_numbers_data_version`, `sldf_numbers_schema_version`. Inherited system
facets: `sldf_numbers_default_system`, `sldf_numbers_digits`,
`sldf_numbers_decimal_separator`, `sldf_numbers_group_separator`,
`sldf_numbers_plus_sign`, `sldf_numbers_minus_sign`, `sldf_numbers_percent_sign`,
`sldf_numbers_per_mille_sign`, `sldf_numbers_infinity`, `sldf_numbers_nan`,
`sldf_numbers_decimal_pattern`, `sldf_numbers_percent_pattern`,
`sldf_numbers_scientific_pattern`, `sldf_numbers_currency_pattern`,
`sldf_numbers_currency_accounting_pattern`, `sldf_numbers_grouping`. Currency:
`sldf_numbers_currency`, `sldf_numbers_currency_symbol`,
`sldf_numbers_currency_name`. Core aliases and truncation/root inheritance are
supported; unknown components return NULL / NOT_FOUND and are not invented.

Formatting output functions share `(locale, number_system, value, ..., out,
cap, out_len)`. `number_system=NULL` uses inherited default. `value` is a
canonical plain decimal literal (`[+/-] digits [.digits]`, at least one digit;
no exponent, locale digits, NaN, infinity, rounding input markers). `out` is a
caller buffer of `cap` `sucs_ex_char_t` slots including NUL; `out_len`, when
non-NULL, receives output codepoints excluding NUL. Status `OK`, `INVALID_ARG`,
`BAD_TAG`, `NOT_FOUND`, `OVERFLOW`. Functions:

- `sldf_numbers_format_decimal` — inherited `decimal_pattern`.
- `sldf_numbers_format_percent` — inherited `percent_pattern`, value × 100.
- `sldf_numbers_format_per_mille` — inherited `decimal_pattern` (positive
  subpattern when `;` present) + per-mille sign, value × 1000.
- `sldf_numbers_format_currency` — inherited `currency_pattern`, localized
  symbol/name + `currency_code`; no rate conversion; `currency_code` required.
- `sldf_numbers_format_currency_accounting` — inherited
  `currency_accounting_pattern`, falling back to `currency_pattern`.
- `sldf_numbers_format_scientific` — basic inherited `scientific_pattern`
  scientific output (`1E3`, `1E-3`; `E0` / `0.###E0`-style family; exponent
  plus/minus; mantissa half-even rounding to pattern `max_frac`, with carry
  renormalizing the exponent; other rounding modes deferred).
- `sldf_numbers_format_integer` — `long long` convenience through decimal.
- `sldf_numbers_format_infinity` — inherited `infinity` symbol (positive
  infinity) as NUL-terminated `sucs_ex_char_t`.
- `sldf_numbers_format_infinity_signed` — same, with inherited minus sign
  prefixed when `negative != 0`.
- `sldf_numbers_format_nan` — inherited `nan` string decoded to
  `sucs_ex_char_t` + NUL. Separate APIs; decimal/percent/currency/scientific
  numeric inputs still reject `NaN` / infinity literals.
- `sldf_numbers_plural(locale, value)` — canonical integer cardinal category
  `ZERO`, `ONE`, `TWO`, `FEW`, `MANY`, `OTHER`. Shipped integer rules:
  default + English-like `ONE`, French `0/1`, Arabic `ZERO/ONE/TWO/FEW/MANY`,
  Russian `ONE/FEW/MANY`, no-category Japanese/Chinese/Korean/Thai; malformed,
  fractional, negative? (integer sign accepted; magnitude used), and
  unclassified values return `OTHER`. (Negative integer operands use `n=abs`.)
- `sldf_numbers_registry_validate(out)` — sorted records/systems/currencies,
  fields, patterns presence, grouping, index, generated invariants.

### 12.4 What is complete, partial, unsupported, deferred

**Completed.** Numeric `latn`, `arab`, `arabext`, `deva`, `fullwide`; output
tested for `latn`, `arab`, `deva`; ten `sucs_ex_char_t` digits; localized
decimal/group/plus/minus/percent/per-mille/infinity symbol data; `nan` string;
positive/negative infinity + NaN special output via dedicated APIs; format patterns; positive/negative; integer and
fractional minimums; `#`/`0`; grouping; `max_frac` rounding is exact-decimal
half-even (carry propagates into integer/grouping; percent scale applied
before rounding); `min_int`, `min_frac`, `grouping` applied. Locale/system fields
sparse + inherited. Basic decimal, integer, percent, currency, accounting,
scientific, listed plural. Currency `USD`, `EUR`, `GBP`, `JPY`, `CNY`, `EGP`
plus `symbol`, `name`; per-locale overrides. `sldf_number_system_kind_t`
reserves numeric. XML schema/data/compiler/generated C/runtime/tests/docs.
**No CLDR conformance claim.**

**Partial.** Number systems implemented are numeric only; shipped coverage is
small. Symbols subset excludes `list`, `currencyDecimal`, `currencyGroup`,
`timeSeparator`, `approximately`, `superscriptingExponent`, `patternDigit`,
`zeroDigit`, separate `exponential`, and alternate NaN/Infinity output forms.
Patterns implement basic CLDR-shaped rendering; `max_frac` half-even rounding
is implemented; `sldf_numbers_format_decimal_mode` and percent/per-mille/
currency/accounting `_mode` variants additionally offer
half-up/half-down/down/up. Rounding increments and significant
digits are deferred. `min_int` padding exists but full CLDR pattern grammar, quoted literals,
prefix/suffix scientific literals, affix spacing, `formatLength`, `pattern`
count/width variants, `pattern` `rtl`, `pad`, `positivePrefix`, and
`negativePrefix` are deferred. Currency implemented only simple `symbol` /
`name` + inherited `¤` patterns; CLDR `count`, `displayName` plural variants,
`symbol-alt-narrow`, `symbol-alt-formal`, `symbol-alt-variant`, per-currency
format overrides, `currencyMatch`, `surroundingMatch`, `insertBetween`, and
cash/digital rounding deferred. Percent/scientific `count`, `alt`, `style`,
`context`, `ordinal`, `narrow`, `short`, `long`, `approx`, `format` variants
deferred. Grouping implemented primary/secondary but pattern inference is
smaller than full CLDR.

**Unsupported / deferred.** Algorithmic numbering systems (`rules`, `latn`-
alternative traditional Chinese/Roman/Ethiopic/Coptic etc.); `type="algorithmic"`;
`numberSystem` alias `native`, `traditional`, `finance`, `nu=...`; UnicodeSet
digits; digit substitution; bidi rendering;
pattern-option rounding modes beyond the explicit decimal-mode API, `roundingIncrement`, significant
digits (`@`), `*`, `+`, `!`, `'` quoting, `E+`, exponent padding nuance,
`superscriptingExponent`, plural-selected patterns; arbitrary input exponent /
`NaN` / infinity; **RBNF** (rule-based number formatting); spellout, ordinal
word, number-to-words, `@` patterns; full CLDR plural-rule expressions,
ordinals, ranges, fractional operands, `c`/`e`/`v`/`w`/`f`/`i`, CLDR
samples, `pluralRanges`; currency rate conversion, territory currency
derivation, supplemental currency data, cash rounding; relative numbers;
compact/short/long numbers; `rbnf`; CLDR `aliases`, supplemental inheritance,
`numberingSystem` references across documents; `symbols` `numberSystem`
attribute; `formats` `numberSystem` attribute; CLDR XML import.

### 12.5 Known limitations and verification

Shipped locales are root + English (+ `en-US`,`en-GB`) + German + French +
Arabic (+ `ar-EG`) + Japanese + Chinese, illustrative not full CLDR. Exact
formatting output shown by tests, not CLDR conformance. No hidden dynamic
loading. `format_decimal`/percent/currency apply pattern `max_frac`
half-even rounding only; other modes/increments are not implemented.
`format_scientific` applies mantissa half-even rounding to pattern
`max_frac`; other scientific rounding modes are deferred. `format_locale`, etc. in
Phase 2 are unaffected; no further directories are created.

Positive coverage `tests/test_suts_sldf_numbers.c`; rejection coverage listed
above; `unified/test_unified.c` includes `suts/suts_sldf_numbers.h`. Verify
full build + `ctest`, `verify-docs`, `sldf-xmlc --check`, strict C99
freestanding compilation, regression with Core + General + Numbers.

---

## 13. Phase 4 — Gregorian Dates

Phase 4 adds **complete Gregorian-calendar** locale data and rendering in a
separate `suts_sldf_dates` module. It does not alter Core, General, Numbers,
legacy temporal fields, generated earlier-phase data, or public ABI. Output is
caller-buffered `sucs_ex_char_t`; generated strings remain read-only UTF-8.
No XML, files, heap, hidden data, runtime loading, or non-freestanding runtime
calls are introduced.

### 13.1 XML schema/data and generated C

- Namespace `urn:superunicode:sldf:dates:1.0`.
- Schema `data/sldf/schema/sldf-dates-1.0.xsd`.
- Sparse XML `data/sldf/dates/`: root + English (+`en-US`,`en-GB`) + German +
  French + Japanese + Chinese. Every locale key names a compiled Core tag.
- `<locale id="...">`, then optional `<months context="format">` or
  `<months context="stand-alone">`, `<weekdays context="format">` or
  `<weekdays context="stand-alone">`, `<quarters context="format">` or
  `<quarters context="stand-alone">`, `<am-pm>`, `<eras>`, `<patterns>`.
  Repeated independently inherited name forms are allowed. `<months>` defaults
  `context="format"`.
- `<months><month number="1..12" wide="..." abbreviated="..."
  narrow="..."/></months>`. Partial slots inherit independently. Weekday
  `number="0..6"` is Sunday..Saturday; `wide`, `abbreviated`, `narrow`.
  `<quarters><quarter number="1..4" wide="..." abbreviated="..."
  narrow="..."/></quarters>`. Quarter numbers are 1=first through 4=fourth.
- `<am-pm am="AM" pm="PM"/>`. `<eras bce="BC" ce="AD" bce-wide="Before
  Christ" ce-wide="Anno Domini" bce-narrow="B" ce-narrow="A"
  bce-abbreviated="BC" ce-abbreviated="AD"/>`. `bce`/`ce` are abbreviated;
  `bce-abbreviated`/`ce-abbreviated` are aliases; BCE/CE aliases map to era
  fields. Wide/narrow forms inherit back to abbreviated when absent.
- `<patterns date-full date-long date-medium date-short time-full time-long
  time-medium time-short datetime-full datetime-long datetime-medium
  datetime-short>`. Format vs. stand-alone **names** are separate; context
  forms are not silently invented beyond CLDR `stand-alone`→`format` alias
  fallback.
- `sldf-xmlc` dispatch; strict attributes/shape; duplicate locale/month/
  weekday checks; month/day range checks; pattern letter + quote validation;
  schema/data version agreement; Core key checks; deterministic records,
  arrays, index; `--check`. Generated `suts_sldf_dates_data.{c,h}` checked in.

```c
typedef struct { /* sldf_dates_generated_t */
    const sldf_date_record_t* records; size_t record_count;
    const uint16_t* index; size_t index_size;
    const char* schema_version; const char* data_version;
} sldf_dates_generated_t;
extern const sldf_dates_generated_t suts_sldf_dates_generated;
```

### 13.2 Runtime API

Registry `sldf_dates_record`, `sldf_dates_record_at`, `sldf_dates_registry_count`,
`sldf_dates_version_string`, `sldf_dates_data_version`,
`sldf_dates_schema_version`. Alias, truncation, Core-parent + root inheritance;
per-slot and per-facet inheritance. Unknown names/patterns are not invented.

Names `sldf_dates_month_name`, `sldf_dates_weekday_name`, `sldf_dates_am`,
`sldf_dates_pm`, `sldf_dates_era_bce`, `sldf_dates_era_ce`, `sldf_dates_era_bc`,
`sldf_dates_era_ad`. Patterns `sldf_dates_date_pattern`,
`sldf_dates_time_pattern`.

Calendar `sldf_dates_is_leap_year`, `sldf_dates_days_in_month`,
`sldf_dates_days_in_year`, `sldf_dates_day_of_year` (1..366 or `-1` invalid),
`sldf_dates_valid`, `sldf_dates_weekday`, `sldf_dates_iso_week` (ISO
week-year/week; false + unchanged outputs for invalid dates/NULL),
`sldf_dates_weekday_of_month` (1..5 or `-1`), `sldf_dates_iso_weeks_in_year`
(52/53), `sldf_dates_add_days` (date arithmetic preserving time/tz),
`sldf_dates_days_between` (signed civil-day difference, date-only).
`sldf_dates_iso_weekday` (Mon=1..Sun=7 or `-1`),
`sldf_dates_add_months`/`sldf_dates_add_years` clamp day to target month end.
Invalid/NULL/int32-overflow arithmetic fails without modifying outputs.
ISO week-date <-> Gregorian conversion (`sldf_dates_to_iso_week_date`,
`sldf_dates_from_iso_week_date`) is provided with week-range validation.
Proleptic Julian <-> Gregorian conversion is provided via Julian Day Numbers
(no historical adoption cutovers, no other calendars, no named zones/DST).
`sldf_datetime_t`: year/month/day + hour/minute/second +
nanosecond + `timezone_offset_minutes`. Proleptic Gregorian; years including
BCE; 24-hour time; no leap seconds; timezone offset range `-1439..1439`; no
named zones. Month/day, time, nanosecond checks.

`sldf_dates_format_pattern`, `sldf_dates_format_date`,
`sldf_dates_format_time`, `sldf_dates_format_datetime`, `sldf_dates_format_interval`.
`sldf_dates_format_interval` uses compact same-day `date start - end`, and full
`start - end` across days. `format_datetime` uses inherited `datetime_*` patterns
(`{0}` time + `{1}` date, order/separator locale-specific).

**Pattern fields** (CLDR-shaped): `G`,`GG`,`GGG`,`GGGG`,`GGGGG` era
(abbreviated/wide/narrow); `y` era-year, `yy` two-digit, `Y`
ISO-week-year, `u` astronomical year; `M` format month, `L` stand-alone month
(independent generated forms with `stand-alone`→`format` alias fallback),
numeric `M/MM`, `MMM/MMMM/MMMMM`, `L...`; `d`,`dd`
day; `D` day-of-year; `E`,`EE`,`EEE`,`EEEE`,`EEEEE`; `e`,`ee`,`eee`,`eeee`,
`eeeee`,`c`,`cc`,`ccc`,`cccc`,`ccccc` weekday (`c` uses stand-alone); `Q`,`QQ`,
`QQQ`,`QQQQ`,`QQQQQ`,`q`,`qq`,`qqq`,`qqqq`,`qqqqq` quarter (numeric;
`QQQ` abbreviated; `QQQQ` wide; `QQQQQ` narrow; `q` stand-alone); `a` AM/PM;
`b` midnight/noon/AM/PM; `B` extended
midnight/noon/morning/afternoon/evening/night (shipped generated names for
`midnight`,`noon`,`morning`,`afternoon`,`evening`,`night` are inherited when
present; built-in English labels are used only if no generated value exists);
`h`,`hh`; `H`,`HH`; `k`,`kk`; `K`,`KK`; `m`,`mm`; `s`,`ss`; `S...` fraction;
`A` ms in day; `w`,`ww`,`W`,`F`,`g`; `z`,`zz`,`zzz`,`zzzz`, `Z`,`ZZ`,`ZZZ`,
`ZZZZ`,`ZZZZZ`, `X`,`XX`,`XXX`,`XXXX`,`XXXXX`, `x`,`xx`,`xxx`,`xxxx`,`xxxxx`,
`O`,`V`,`v`. Timezone `X`/`x` ISO offset; `Z` RFC; `z` `UTC±HH:MM`; `O`/`V`/
`v` `GMT±HH:MM` / `UTC`; no named zone or DST.

Quoted literals `'` / `''`; `''` inside quotes; unterminated quotes and
unsupported letters rejected. All repetitions handled; `S` renders/pads actual
nanosecond digits. `format_*` returns `OK`, `INVALID_ARG`, `BAD_TAG`,
`NOT_FOUND`, `OVERFLOW`.

### 13.3 What “full” means; scope boundaries

**Complete for this Phase 4 Gregorian module:** every feature listed above has
XML or generated root data where locale-specific content exists, compiler
emission/validation, runtime implementation, tests, and this documentation.
No Gregorian feature listed here is stubbed. Root supplies complete calendar
names and patterns; other locales are sparse. Context-form and locale-data
completeness is per shipped locale, not a claim every language is shipped.

**Boundaries (not claims of unfinished Gregorian fields):** no non-Gregorian
calendar (Buddhist, Chinese lunisolar, Coptic, Dangi, Ethiopic, Hebrew,
Indian, Islamic, Japanese imperial, Persian, ROC, ...); no algorithmic or
CLDR calendar aliases; no named time-zone database, zone aliases, exemplar
cities, metazones, DST rules, local-to-UTC conversion, timezone transition,
offset seconds, leap seconds, or UTC-offset scheduling; no CLDR supplemental
territory→zone/calendar/currency inference; no CLDR `distinguishing`,
`alt`, `menu`, `contextTransforms`, `relative`, `relativeTime`, `future`,
`past`, `displayName`, `appendItems`, `appendItem`, `intervalFormatFallback`,
`intervalFormatItem`, named interval ids, CLDR `dateTimeFormat`, `available`
formats, `stock`, `formatLength`, `pattern` count, plural keyword, ordinal,
rounding, `firstDay`, `minDays`, `weekend`, or `weekOfYear` supplemental
extensions; no arbitrary unlisted pattern letters. Full CLDR conformance,
CLDR XML import, other locales, and later phases are **not** claimed. These
are module boundaries, not placeholders inside completed Gregorian features.

**Known operational limits:** output `OVERFLOW`; no synthesis for missing
localized names; `root` data is complete English; per-locale coverage is
smaller than CLDR; interval ordering/calendar legality of `end` vs `start`
is caller responsibility; no allocation and no reentrancy mutation (all data
read-only; no global mutable state).

### 13.4 Negative tests + verification

`tests/sldf_xmlc/invalid_dates/` rejects `unknown_dates_locale`,
`duplicate_date_locale`, `bad_date_pattern`, `bad_month_number`,
`duplicate_month`. `tests/test_suts_sldf_dates.c` covers leap years, Gregorian
weekdays, names, inherited patterns, styles, fields, quarters, eras, day
periods, hour cycles, fractional seconds, day-of-year/week, timezone offsets,
combined output, intervals, registry validation, invalid values/patterns,
overflow, locale errors. `unified/test_unified.c`. Verify full build + `ctest`,
`verify-docs`, `sldf-xmlc --check`, strict C99 `-nostdlib -ffreestanding`
`-pedantic -Wall -Wextra -Werror`, generated deterministic `sldf-generate`.

---

## 14. Phase 5 — Collation

Phase 5 adds generated **CLDR-style collation registration** in
`suts_sldf_collation`, not a new collation algorithm. Ordering uses the
existing SUTS-001 **SUCA** freestanding engine. XML source:
`data/sldf/collation/`, schema `data/sldf/schema/sldf-collation-1.0.xsd`;
namespace `urn:superunicode:sldf:collation:1.0`. Generated checked-in C:
`src/suts/generated/suts_sldf_collation_data.{c,h}`. Core tag + collation
`type` keys; `standard`, `phonebook`, `search`, ...; `root`, per-locale,
`type` fallback, Core-parent + root inheritance; sparse settings. Generated
records sorted by tag + type. No XML/file/heap runtime.

XML `<locale id>` contains `<collation type>`. `<setting key value>` keys:
`strength` (`primary`,`secondary`,`tertiary`,`quaternary`,`identical`),
`backwards`, `normalization`, `case-first` (`lower-first`,`upper-first`,`off`),
`numeric`, `alternate` (`non-ignorable`,`shifted`,`blanked`,`shift-trimmed`),
`reorder`. `<rules value="...">` stores raw rules only. `has_*` generated
flags preserve explicitly false/zero inherited settings. `sldf-xmlc`
validation + deterministic emission + `--check`. Negative fixtures under
`tests/sldf_xmlc/invalid_collation/`.

Runtime `sldf_collation_record`, `sldf_collation_record_exact`,
`sldf_collation_options` (effective inherited SUCA options + numeric flag), registry,
metadata, `sldf_collation_key`, `sldf_collation_compare`, validation.
`sldf_collation_key` uses caller `suts_suca_weight_t` scratch +
`suts_suca_key_t`; `sldf_collation_compare` uses inherited SUCA options:
strength; backward secondary; normalization; case-first; alternate/variable.
When inherited `numeric=true`, `sldf_collation_compare` additionally orders
embedded integer and decimal runs numerically using the locale numbering-system
digits (ASCII fallback retained; leading zeros ignored; integer then
right-zero-padded fraction, then SUCA tie-break);
`sldf_collation_key` transforms digit runs to a sortable fixed-width-length
encoding (bounded 4096-codepoint transform buffer and significant length
< 10000, else `OVERFLOW`) and runs SUCA once over the transformed text. No
SUCA `numeric` knob is added. Input `sucs_ex_char_t`; `result`
ordering integer. Shipped data root + `en`
numeric + `en` dictionary (secondary) + `en` search (primary) + Arabic numeric +
French backwards + German phonebook shell.

**CLDR boundary:** raw CLDR `<rules>` are recorded but **not evaluated**;
`reorder` recorded but not applied; `numeric` implemented for embedded
integer/decimal runs in both `sldf_collation_compare` and
`sldf_collation_key` using locale digits, not full CLDR numeric ordering or
SUCA numeric extension;
no CLDR collation syntax conversion (`&`, `<`, `<<`, `<<<`, `=`,
`<<<<`, `=<<`, contractions, expansions, context-before, `x`, `extend`,
`prefix`, `reset`, `p/c/s/t/i`, `pc/sc/tc/ic`, `suppressContractions`,
`optimize`, `[import]`, `[reorder]`, `[suppressContractions]`, `[optimize]`,
`[tailoring]`, `[version]`, `[alternate]`, `[backwards]`, `[caseFirst]`,
`[caseLevel]`, `[hiraganaQuaternary]`, `[maxVariable]`, `[normalization]`,
`[numeric]`, `[reorder]`, `[strength]`, `[variableTop]`), no collation type
fallback supplemental data, no per-collation custom rules, no reorder groups,
no collation `alt`, `draft`, `references`, `validSubLocales`, `inherit`,
`alias`, `import`, `base`, `version`, `ICU4X`, ICU, Babel differential
conformance, or full CLDR Part 5. Full CLDR conformance is **not** claimed.

**Completed sophisticated core:** generated XML+C pipeline, locale/type +
facet inheritance, SUCA key/compare, sparse overrides with explicit false,
validation, registry, negative tests, docs. **Known limits:** German `phonebook`
is not automatically selected for `de-CH` or `de-AT` without supplemental
matching; `search` uses `standard` fallback only; type fallback `standard`;
unknown components not invented. Remaining implementation requires converting
CLDR collation rules into SUCA `suts_suca_rule_t` while preserving contractions,
expansions, context, reordering, case/accent tailoring, generated overlays,
and proving differential + CLDR conformance.

---

## 15. Phase 6 — Supplemental

Phase 6 adds a separate **Supplemental** module (`suts_sldf_supplemental`) in
`include/suts/suts_sldf_supplemental.h`, `src/suts/suts_sldf_supplemental.c`,
generated `src/suts/generated/suts_sldf_supplemental_data.{c,h}`, XML schema
`data/sldf/schema/sldf-supplemental-1.0.xsd`, and data in
`data/sldf/supplemental/`. Namespace `urn:superunicode:sldf:supplemental:1.0`.
Runtime is immutable generated C99; no XML, files, allocation, or dynamic
loading. Offline converter `tools/cldr_supplemental_import.py` converts upstream
Unicode CLDR `likelySubtags.xml` + `supplementalData.xml` `weekData` +
`numberingSystems.xml`; CLDR XML
is not shipped as runtime data. The
Unicode CLDR license is retained in `data/sldf/dates/CLDR-UNICODE-LICENSE.txt`.

### 15.1 Implemented CLDR slice: `likelySubtags`

Document element `sldf-dataset`, `schema-version="1.0"`, required `data-version`,
optional `generator`. `<likely-subtag from="..." to="...">`; `from`,`to`
nonempty. `from` is lowercased; `_`→`-`; `to` retains CLDR case + components
with `_`→`-`. Duplicate normalized `from`, duplicate + sorted generated records,
malformed/missing fields, bad namespace, version mismatch, unknown attributes,
and unknown elements are rejected by `sldf-xmlc`; XSD expresses the XML shape. `sldf-xmlc` validates + deterministically emits;
`--check` verifies checked-in C. Regenerate `sldf-xmlc -o src/suts/generated
data/sldf`; verify `sldf-xmlc --check -o src/suts/generated data/sldf`. The
shipped table contains **7868** records converted from current upstream CLDR
`likelySubtags`. Generated `.from` keys sorted + lowercased. No `↑↑↑`, `root`,
or inheritance placeholder output; unspecified components are not synthesized.

Runtime `sldf_supplemental_version_string`, `sldf_supplemental_data_version`,
`sldf_supplemental_schema_version`, `sldf_supplemental_likely_subtag_count`,
`sldf_supplemental_likely_subtag_at`, `sldf_supplemental_likely_subtag_exact`,
`sldf_supplemental_likely_subtags`, `sldf_supplemental_registry_validate`.
Source records use `sldf_likely_subtag_t`;
`SUTS_SLDF_SUPPLEMENTAL_MAX_TAG_LEN` bounds canonical matching keys.
Sorted generated table + binary search. `_`→`-`, ASCII case normalization.
Input `root` (only `root`, not `root-*`) returns `SUTS_SLDF_NOT_FOUND`; invalid
tags return `SUTS_SLDF_ERR_BAD_TAG`; `NULL` returns `SUTS_SLDF_ERR_INVALID_ARG`;
too-small `cap`, including zero, returns `SUTS_SLDF_ERR_OVERFLOW`; no match
returns `SUTS_SLDF_NOT_FOUND`. Output requires `len(to)+1`. `out` receives
generated `to`; `out` is unchanged on error.On success `out` is NUL-terminated.
No output truncation is performed. `sldf_supplemental_likely_subtag_exact`
applies `_`→`-`, case normalization. It returns `NULL` for absent + invalid keys.

**Matching order** for a valid non-root tag, after exact normalized key:
1. reduce variants (one at a time; retain script + territory) while querying
   language + script + territory + remaining variants;
2. language + script (if script present);
3. language + territory (if territory present);
4. language;
5. `und`. Wording in the component-reduction list also reduces script +
   territory combinations: query `lang_script_territory`→`lang_script`→
   `lang_territory`→`lang`. Script titlecase + territory case are canonicalized
   by SLDF Core parser; matching keys emitted by this module are lowercase.
   CLDR `und-*`, `und`, `und-Latn-*`, `und-419`, `zh-*`, `en-*`, `sr-*`, etc.
   are consulted only when generated `from` keys match; no key invented.
   `language + script` means generated `lang-script`, `language + territory`
   generated `lang-territory`. `root` is not maximized. Variants are canonical
   (lexicographic) after SLDF Core parsing. Exact matching still accepts
   normalized original ordering only if generated `from` contains it. Failed
   exact matching attempts continue through truncation. **No private-use,
   extension, grandfathered, non-RCCR, or arbitrary BCP47 extension matching
   is claimed.** `UND` + `und` case variants normalize. `he`, `iw`, `in`, `ji`,
   `jw`, `mo`, `tl`, etc. are not rewritten here unless generated `from`
   contains them.

### 15.1b Implemented CLDR slice: `weekData`

`<week-data territory="..." first-day="..." min-days="..." weekend-start="..."
weekend-end="...">`. Territory is uppercased + validated (2–3 alphanumeric,
e.g. `US`, `001`); weekday codes are `sun`..`sat` (Sunday=0..Saturday=6);
`min-days` is 1..7. Duplicate normalized territory, bad weekday/min-days,
empty week-data, bad namespace, version mismatch, unknown attributes/elements
are rejected by `sldf-xmlc`. The converter merges CLDR primary
`firstDay`/`minDays`/`weekendStart`/`weekendEnd` by territory (skipping `alt`
variants such as GB Sunday), fills missing aspects from world `001`, and emits
**156** sorted effective records in `data/sldf/supplemental/week_data.xml`.

Runtime `sldf_supplemental_week_data_count`, `sldf_supplemental_week_data_at`,
`sldf_supplemental_week_data_exact` (ASCII case-insensitive territory),
`sldf_supplemental_week_data_for_locale` (canonicalizes `_`→`-` + case +
Core aliases, extracts territory, falls back to `001` for root/territory-less/
unlisted, NULL only for malformed). `sldf_supplemental_registry_validate`
also validates sorted week records, ranges, `has_*` fields, and `001` presence.
CLDR `weekOfPreference` is converted to **74** `<week-preference locale
ordering>` records in `data/sldf/supplemental/week_preference.xml` (locale
normalized `_`→`-` + case; ordering tokens validated as
`weekOfYear`/`weekOfMonth`/`weekOfDate`/`weekOfInterval`). Runtime
`sldf_supplemental_week_preference_count/at/exact/for_locale`: exact canonical
locale, then language-only, then `und`; NULL only for malformed or no `und`.

Currency fractional metadata is converted to **76**
`<currency-fraction code digits rounding cash-digits? cash-rounding?>`
records in `data/sldf/supplemental/currency_fractions.xml` (including
`DEFAULT`; USD uses DEFAULT). Runtime
`sldf_supplemental_currency_fraction_count/at/exact/for_code`
(exact ASCII case-insensitive; `for_code` falls back to `DEFAULT`).

Hour-cycle preferences are converted to **277** `<hour-cycle key preferred
allowed>` records in `data/sldf/supplemental/time_data.xml` (keys are
territories or canonical locales). Runtime
`sldf_supplemental_hour_cycle_count/at/exact/for_locale` (exact locale, then
territory, then `001`). Tokens validated against `H`/`h`/`K`/`k`/`hb`/`hB`.

Calendar preferences are converted to **52** `<calendar-preference territory
ordering>` records in `data/sldf/supplemental/calendar_preference.xml`.
Runtime `sldf_supplemental_calendar_preference_count/at/exact/for_locale`
(territory, falling back to `001`).

Territory containment is flattened from official CLDR edges to **1219**
`<territory-contains ancestor descendant>` transitive pairs in
`data/sldf/supplemental/territory_containment.xml` (grouping/deprecated
elements excluded). Runtime
`sldf_supplemental_territory_contains_count/at/contains` (strict, transitive).

Global numbering-system metadata is converted to **97**
`<numbering-system id type digits|rules>` records in
`data/sldf/supplemental/numbering_systems.xml`. Numeric systems require
exactly ten digit codepoints and no `rules`; algorithmic systems require
`rules` and no `digits`. Runtime
`sldf_supplemental_numbering_system_count/at/exact` (ASCII case-insensitive
id). This metadata does not add algorithmic rendering to Phase 3.

### 15.2 Boundaries

Completed: generated full converted `likelySubtags` + effective `weekData` +
`weekOfPreference` + numbering-system metadata + currency fractions +
hour-cycle preferences + calendar preferences + territory containment,
schema, validation, sorted
emission, registry, normalization, exact + component truncation + `und`
matching, week territory/locale lookup, week-preference lookup, `root`,
`NOT_FOUND`, `OVERFLOW`, invalid data checks, negative fixtures
`tests/sldf_xmlc/invalid_supplemental/` (`duplicate_from`, `bad_namespace`,
`missing_from`, `missing_to`, `duplicate_week_territory`, `bad_weekday`,
`bad_min_days`, `duplicate_week_preference`, `bad_week_ordering`,
`duplicate_numbering_system`, `bad_numbering_system_type`,
`missing_numbering_digits`, `duplicate_currency_fraction`,
`bad_currency_digits`, `duplicate_hour_cycle`, `bad_hour_cycle_token`,
`duplicate_calendar_preference`, `bad_calendar_ordering`,
`duplicate_territory_contains`, `self_territory_contains`),
`tests/test_suts_sldf_supplemental.c`,
`unified/test_unified.c`.
Partial: Phase 6 implements `likelySubtags` + `weekData` (+ preference) +
numbering-system metadata + currency fractions + hour-cycle preferences +
calendar preferences + territory containment only.
Unsupported/deferred: `parentLocale`, `aliases`, `territoryInfo`,
`territories`, calendar data/aliases,
currency territory/date-range data,
`dayPeriod`, `measurementData`, `unitPreferences`,
`ordinals`, `plurals`, `pluralRanges`, `rbnf`, `transforms`, `metadata`,
`supplementalMetadata`, `timeZone`, `zone`, `metaZones`, `windowsZones`,
`primaryZones`, `references`, `draft`, `alt`, inheritance marker evaluation,
CLDR `validSubLocales`, likely-subtag overrides, CLDR full Supplemental + full
CLDR conformance. No additional supplemental directory slices are placeholders.

**Known limitations:** generated output targets are preserved + `_`→`-`, not
re-canonicalized; matching uses only components accepted by SLDF Core's RCCR
parser; variant order is canonicalized; no alias resolution is applied before
likely-subtag matching; output `OVERFLOW`; no dynamic data; no CLDR conformance
claim. Regeneration reproducibility depends on deterministic `sldf-xmlc`
emission; upstream CLDR conversion is build-host only.

---

## 16. Phase 7 — Keyboards

Phase 7 adds separate **Keyboards** `suts_sldf_keyboards`, public
`include/suts/suts_sldf_keyboards.h`, runtime `src/suts/suts_sldf_keyboards.c`,
generated `src/suts/generated/suts_sldf_keyboards_data.{c,h}`, schema
`data/sldf/schema/sldf-keyboards-1.0.xsd`, XML `data/sldf/keyboards/`, generated
C emission + validation in `sldf-xmlc`, `sldf-generate`, CMake + unified
registration, tests + rejection fixtures `tests/sldf_xmlc/invalid_keyboards/`.

Namespace `urn:superunicode:sldf:keyboards:1.0`. `<locale id>` +
`<keyboard id>` + `<mapping layer key output>`. `output` XML UTF-8 is decoded +
emitted as immutable `sucs_ex_char_t`; output has no NUL terminator. `from`
CLDR `_` conversion is not assumed; SLDF canonical locale matching applies
`_`→`-`, case canonicalization + registered aliases. `root`, per-locale + Core
parent + root inheritance; `keyboard` default `standard`; `layer` default
`base`; press falls back requested-layer → base within each locale before
walking to the parent locale.
Validation rejects unknown locales, duplicate keyboards, duplicate mappings,
missing fields, invalid UTF-8 output, bad namespace, version mismatch, unknown
attributes/elements; generated records + mappings sorted; deterministic `--check`.
No runtime XML/files/heap.

Runtime `sldf_keyboards_version_string`, `sldf_keyboards_data_version`,
`sldf_keyboards_schema_version`, `sldf_keyboard_registry_count`,
`sldf_keyboard_record_at`, `sldf_keyboard_record_exact`, `sldf_keyboard_record`,
`sldf_keyboard_mapping_count`, `sldf_keyboard_mapping_at`,
`sldf_keyboard_mapping_exact`, `sldf_keyboard_press`, `sldf_keyboard_registry_validate`.
`sldf_keyboard_press` `key` names a physical/virtual key, not output; output
requires `cap >= output_length`; `OVERFLOW`, `BAD_TAG`, `INVALID_ARG`,
`NOT_FOUND`; output + `out_len` unchanged on error; output is unchanged when
overflow; no NUL reservation; `cap=0` for a matching key returns `OVERFLOW`;
`root` works. `SUTS_SLDF_KEYBOARD_MAX_*`. Shipped `root` `standard` has base + shift
letters + digits + shifted digit punctuation + `space`/`enter` (LF)/`tab` (HT)/
`backspace` (BS), `escape` (ESC), `delete` (DEL) (codepoint outputs only, no
editing semantics);
shipped sparse `de`
QWERTZ override swaps `y`/`z` in base + shift; shipped sparse `fr` AZERTY
override swaps letter positions `q`/`a` and `w`/`z` in base + shift (AZERTY
punctuation positions such as QWERTY `;` → `m` are not letter-named keys here),
with all other mappings inherited per-mapping from root. Not physical QWERTY
geometry + not full keyboard. Tests include `en`/`de`/`de-AT`/`fr` inheritance,
shift + base letters + digits + punctuation + space, invalid + overflow +
registry order.

Unconditional transform rules `<transform from to>` are applied by
`sldf_keyboard_transform` root-first through the locale chain (sequential
non-overlapping replacements, bounded intermediate buffer). Shipped German
digraphs: `ae`→ä, `oe`→ö, `ue`→ü, `ss`→ß. CLDR context transforms
(before/after, markers, variables) are **not** implemented.

**CLDR Keyboards boundary.** SLDF `keymap` syntax is **not** CLDR Keyboard 3.0
XML. No upstream converter; no importing `keyboards/3.0`, `keys`, `key`
elements, `display`, `names`, `settings`, `version`, `locales`, `conformsTo`,
`draft`, `references`, `keyboard` attrs + metadata, CLDR `<layers>`, `<layer
id>`, `<row>`, `<key id>`, `<key ... output>`, key IDs inheritance, `<import>`,
`<localeName>`, `<version>`, `<generation>`, `<info>`, `<names>`, `<name>`.
No transforms (`<transforms>`, `<transform>`, `<transformGroup>`, `<reorder>`,
`<backspace>`, `<string>`, `<marker>`, `<emit>`, `<set>`, `<unset>`, `<if>`,
`<then>`, `<else>`, `<choice>`, `<checkpoint>`, `<reset>`, `<bksp>`),
context/before/after, `from`, `to`, `longPress`, `multiTap`, `sticky`,
`switch`, `gap`, `width`, `hint`, `label`, `shift`, `caps`, `alt`, `ctrl`,
`command`, `option`, `super`, `meta`, modifier masks, `@` UnicodeSet key IDs,
marker substitution, variable store, initial/final context, composition,
decomposition, reordering, caret/backspace semantics, OS/IME integration,
French + other shipped CLDR keyboards + complete locale coverage, raw CLDR
`↑↑↑`, `inherit`, `alias`, or full CLDR Part 7. **No full CLDR Keyboards
conformance.**

**SuperUnicode boundary.** Unicode XML output is widened into `sucs_ex_char_t`;
SuperUnicode-only output requires generated `sucs_ex_char_t` data not available
through UTF-8 CLDR. No Unicode shaping substitution beyond key output.

**Remaining implementation.** Convert upstream CLDR keyboards into SLDF keyboard
records; implement full layer + modifier resolution, transforms, reordering,
backspace, markers, keyboard inheritance aliases + physical/virtual key models,
OS event adaptation, generated overlays + conformance test vectors. Phase 6
Supplemental does not provide keyboard supplemental matching. Phase 8 + Phase 9
remain separate.

---

## 17. Phase 8 — Person Names

Phase 8 adds separate **Person Names** `suts_sldf_person_names`, public
`include/suts/suts_sldf_person_names.h`, runtime `src/suts/suts_sldf_person_names.c`,
generated `src/suts/generated/suts_sldf_person_names_data.{c,h}`, schema
`data/sldf/schema/sldf-person-names-1.0.xsd`, XML `data/sldf/person-names/`,
`sldf-xmlc`, `sldf-generate`, CMake + unified registration, tests + rejection
fixtures. Namespace `urn:superunicode:sldf:person-names:1.0`. Unicode CLDR
license is retained in `data/sldf/dates/CLDR-UNICODE-LICENSE.txt`.

**XML.** `<locale id>` + `<person-name order length usage formality>` +
`<pattern value="...">`. `order` `givenFirst`/`surnameFirst`; `length`
`long`/`medium`/`short`; `usage` `referring`/`addressing`/`monogram`;
`formality` `formal`/`informal`. `order="sorting"`, `<alias>`, unknown fields,
unknown modifiers, duplicate records + duplicate keys, missing `order`,
`length`, `usage`, `formality`, `value`, malformed fields + bad namespace +
version mismatch rejected. Required record attributes are `order`, `length`,
`usage`, `formality`; required pattern attribute is `value`; `value` must not be
empty. Patterns are emitted as immutable read-only C strings; generated records
sorted by `tag,order,length,usage,formality`; `--check`; no runtime XML/files/
heap. Shipped data: converted real CLDR `en` `personNames` `namePattern`s for
supported keys (36 records; `order="sorting"` skipped, `<alias>` resolved), converted
CLDR `ja` patterns for supported keys (24 records; `↑↑↑` inheritance patterns
skipped so markers never leak), converted CLDR `de` patterns (34 records),
converted CLDR `fr` patterns (36 records, incl. `-initial-retain`),
converted CLDR `ko` patterns (26 records),
converted CLDR `es` patterns (35 records) +
converted CLDR root patterns (36 records, same-file `<alias>` entries
resolved by the converter) + root fallback. Converter
`tools/cldr_person_names_import.py` reads upstream CLDR `common/main`,
`CLDR_MAIN`, `CLDR_LOCALE`, `SLDF_PERSON_NAMES_OUT`; it filters to supported
order + converted patterns and skips unresolved `↑↑↑` patterns. Keys whose
CLDR pattern was an inheritance marker fall back per-key through Core parents
to root records only where a root record for that exact key exists; otherwise
`NOT_FOUND`. No Unicode case mapping added.

**Registry + matching.** `sldf_person_names_version_string`,
`sldf_person_names_data_version`, `sldf_person_names_schema_version`,
`sldf_person_name_registry_count`, `sldf_person_name_record_at`,
`sldf_person_name_record_exact`, `sldf_person_name_record`, `sldf_person_name_format`,
`sldf_person_name_registry_validate`. Locale canonicalization `_`→`-`, case +
registered Core aliases; `root`, per-locale, Core-parent + root inheritance;
valid `unknown` locale + root fallback; malformed locale returns `BAD_TAG`.
`root` + `en` + shipped locales covered; `en-US`, `EN_US`, etc. match `en`.

**Fields.** `title`, `given`, `given2`, `surname`, `surname2`, `generation`,
`credentials`, `given-informal`, `surname-prefix`, `surname-core`. Empty
`surname` can derive from `surname-prefix` + `surname-core`; empty
`surname-core`→`surname`; empty `given-informal`→`given`. Unspecified fields
empty. `sldf_person_name_value_t` uses caller `sucs_ex_char_t* value`, `length`;
no NUL terminator; `value=NULL`,`length=0` empty. `sldf_person_name_fields_t`
supplies all fields listed.

**Rendering.** Supported pattern fields + modifiers are exactly those emitted by
the generated `en` CLDR conversion + renderer implemented here: `given`,
`given-initial`, `given-monogram-allCaps`, `given-informal`,
`given-informal-monogram-allCaps`, `given-informal`, `given2`, `given2-initial`,
`given2-monogram-allCaps`, `surname`, `surname-initial`, `surname-monogram-allCaps`,
`surname-prefix`, `surname-core`, `credentials`, `generation`, `title`, plus
renderer-supported `given-monogram`, `given-informal-monogram`,
`given-informal-initial`, `given-allCaps`, `given2-monogram`, `surname-monogram`,
`surname-allCaps`, `surname-prefix-initial`, `surname-prefix-initial-allCaps`,
`surname-core-initial`, `surname-core-initial-allCaps`, `surname-core-monogram-allCaps`,
plus `-initial-retain` variants for `given`/`given2`/`surname`/`surname-core`.
`sldf-xmlc` accepts renderer-supported fields; conversion does not introduce
unsupported CLDR fields. `-initial`/`-monogram` render the first
SUAS-006 STS grapheme cluster (initial adds `.`); hard-coded, not
generated CLDR `initialPattern`. `-initial-retain` renders an initial + `.` per
space/hyphen segment, retaining separators (`Anne-Marie` → `A.-M.`).
`-monogram` renders first `sucs_ex_char_t`;
`-monogram-allCaps`, `-initial-allCaps`, `-allCaps` case conversion is **ASCII
only**. No Unicode case mapping. Literal XML
UTF-8 output is widened to `sucs_ex_char_t`.

**Output.** `sucs_ex_char_t* out`, `cap`, `size_t* out_len`; required output
length computed without emission + checked against `cap`; `OVERFLOW`, no
truncation, no NUL reservation, output + `out_len` unchanged on error.
`INVALID_ARG`, `BAD_TAG`, `NOT_FOUND`, `OVERFLOW`.

**Unsupported / deferred.** No `nameOrderLocales`, order inference,
`parameterDefault`, `nativeSpaceReplacement`, `foreignSpaceReplacement`,
`initialPattern`, `initialSequence`, space removal for missing fields,
punctuation trimming, double-space collapse, empty-field punctuation removal,
contextual comma removal, `{{` + `}}`, punctuation normalization, title-case/
lower-case, Unicode casing, `-alt`, `-w`, `-n`,
`-m`, `-formal`, `-style`, `-full`, `-short`, `-long`, `-prefix`, `-core` as
universal modifiers; support is per explicitly listed token. No CLDR PersonNames
`<alias>`, `sorting`, `givenFirstOnly`, `surnameFirstOnly`, `monogramOnly`;
no full CLDR PersonName object variants, locale-specific spacing + punctuation,
surname-prefix/core auto-detection, `surname-prefix` + `surname-core` +
`surname` recomposition beyond `surname` output. No `personNames` data for
locales other than `en`/`ja`/`de`/`fr`/`ko`/`es`/root, no full CLDR inventory + coverage, no CLDR
conformance tests + no full CLDR Part 8. No Phase 9 MessageFormat integration.

**Tests.** `tests/test_suts_sldf_person_names.c`; rejection `duplicate_person_name`,
`bad_namespace`, `missing_pattern_value`, `missing_formality`. Tests cover
converted CLDR `en`, independently known output `Robert J. Smith Jr., MD`,
informal + monogram + case + inheritance + invalid + overflow + no NUL +
registry checks. Rejection `tests/sldf_xmlc/invalid_person_names/`.

---

## 18. Phase 9 — MessageFormat

Phase 9 adds separate **MessageFormat** `suts_sldf_messageformat`, public
`include/suts/suts_sldf_messageformat.h`, runtime `src/suts/suts_sldf_messageformat.c`,
generated `src/suts/generated/suts_sldf_messageformat_data.{c,h}`, schema
`data/sldf/schema/sldf-messageformat-1.0.xsd`, XML `data/sldf/message-format/`,
`sldf-xmlc`, `sldf-generate`, CMake + unified registration, tests + rejection
fixtures `tests/sldf_xmlc/invalid_messageformat/`. Namespace
`urn:superunicode:sldf:message-format:1.0`. No runtime XML/files/heap; generated
records immutable + sorted `tag,id`; generated + `--check`.

**XML.** `<locale id>` + `<message id value="...">`. `id`,`value`, locale `id`,
root `schema-version`,`data-version`, optional `generator`. Nonempty `id` + `value`; required `id`,`value`, malformed + duplicate + bad
namespace + version mismatch rejected. Unknown elements + attrs rejected. Empty
CLDR MessageFormat messages are **not** accepted by this `sldf-xmlc`. Shipped
`root` + `en`. `en` `welcome`,
`user`, `escaped`, `quoted`, `os`, `os-literal`, `input-match`, `input-quoted`,
`local-match`, `local-literal`, `literal-placeholder`, `multi`, `named`, `count`,
`greeting`; root fallback
`welcome`,`user`.

**Simple patterns.** Literal text + `{$name}` named arguments (optional
no-option `:string` identity or `:number` Phase 3 decimal formatting) + MF2 literal
placeholders `{|...|}` (escapes `\|`, `\\`, `\{`, `\}` decoded). A whole message
`{{...}}` is a quoted pattern: only the inner span renders (inner `{$name}` +
escapes still apply). Argument `name`
ASCII alnum + `_` + `-` + `.`; `name` case-sensitive; no duplicate args;
`value` `sucs_ex_char_t*`, `value_length`, `value=NULL`,`value_length=0` empty;
value need not be NUL terminated. `value_length!=0`,`value=NULL` invalid.
Missing arg renders empty. `args=NULL`,`arg_count=0`; `args=NULL`,`arg_count>0`
invalid. Escape `\{`→`{`, `\}`→`}`, `\\`→`\`. No `\u`, `\n`, `\t`, `\r`, `\ `;
no `{|literal|}`, `{}` + `{name}` + `{$name :function}` + options + `$name`
outside `{}`.

**Declarations.** Zero or more `.input {$name}` / `.input {$name :string}` and
`.local $name = {$src}` / `.local $name = {|literal|}` declarations (max 16
total, duplicates/self-references rejected) may precede the body. `.input`
binds to the external argument of the same name; `.local` binds to an earlier
declaration/external argument (optional identity `:string`) or a literal.
Other functions are rejected. After declarations the body must be `.match` or
a whole-message quoted pattern.

**`.match`.** Pattern starts `.match`, optional whitespace, `$name`, one exact
key or `*` + `key {{pattern}}`, `key {{pattern}}` patterns, `{{...}}`, `*`
fallback required; exact key + `*`. Keys may be unquoted identifiers or MF2
literal keys `|...|` (`\|`, `\\`, `\{`, `\}` unescaped); `|*|` is a literal
asterisk key, distinct from unquoted fallback `*`.
Up to 4 selectors; multiple selectors use ordered first-match with
per-position `*` wildcards (single-selector keeps exact-over-fallback).
No `.let`, comments +
whitespace escapes + `.match` quoted-pattern `{{{{` `}}}}`; no leading
whitespace for complex `.match` generated SLDF requirement. `key` matching uses
first `sucs_ex_char_t` scalar values + ASCII key bytes; key compare is exact +
case-sensitive; no plural keyword `one`,`other`,`few`,`many`,`zero`,`two`
inference; no `number`, `integer`, `ordinal`, `plural`, `string`, `select`,
`choose`, `format`, `date`, `time`, `datetime`, `sort`, `test`, `offset`, `if`,
`then`, `else`, `unless`, `match`, `for`, `each`, `iteration`. Selected pattern
can render `{$name}` including matcher `$name` + other args; output + `out_len`
unchanged on error.
`.match` simple validation in `sldf-xmlc` checks implemented shape + placeholders
+ `*`, not full CLDR grammar. Runtime `mf_match_render` implements selection;
no locale-specific variant sorting + `*` priority beyond exact-first + `*`
fallback; exact match scans variants in generated source order. First matching
variant wins; `*` does not preempt exact.

**Locale.** `_`→`-`, case + registered Core aliases; `root`, per-locale,
Core-parent + root inheritance; valid `unknown` locale + root fallback; malformed
locale `BAD_TAG`; `id` generated `id`.

**Rendering + output.** `sldf_messageformat_format`, `sucs_ex_char_t* out`,
`cap`, `out_len`; two-pass required length + `OVERFLOW`, no truncation, no NUL
reservation; output + `out_len` unchanged on `INVALID_ARG`, `BAD_TAG`,
`NOT_FOUND`, `OVERFLOW`, matcher errors; no dynamic allocation. UTF-8 simple
input generated XML is widened; arguments + output `sucs_ex_char_t`. XML `value`
UTF-8 + `\{`,`\}`,`\\`; no Unicode shaping + no bidi + no directional isolates.

**Registry.** `sldf_messageformat_version_string`, `sldf_messageformat_data_version`,
`sldf_messageformat_schema_version`, `sldf_messageformat_registry_count`,
`sldf_messageformat_record_at`, `sldf_messageformat_record_exact`,
`sldf_messageformat_record`, `sldf_messageformat_registry_validate`;
`SUTS_SLDF_MESSAGEFORMAT_MAX_TAG_LEN`, `..._MAX_ID_LEN`, `..._MAX_ARG_LEN`.

**CLDR boundary.** This is an implemented **SLDF simple + `.match`**
(up to 4 selectors) subset, **not** full CLDR MessageFormat 2.0. No generated
CLDR message conversion + no CLDR PersonNames + number + date + time formatting
integration; no ICU MessageFormat + no `ChoiceFormat`; no MF2 `.let`,
quoted pattern escaped forms beyond whole-message `{{...}}`,
placeholder functions + `:` functions except identity `:string` and no-option
`:number` (Phase 3 decimal formatting in the message locale),
`:integer`,
`:date`, `:time`, `:datetime`, `:plural`, `:ordinal`, `:select`, `:choose`,
`:format`, `:sort`, `:test`, `:offset`, options, `skeleton`, `style`, `unit`,
`currency`, `notation`, `precision`, `rounding`, `group`, `region`, `timeZone`,
`calendar`, `numberSystem`, `locale`, `context`, `count`, `ordinal`, `gender`,
`case`, `relative`, `narrow`, `short`, `long`, `full`, `medium`, `formatLength`,
`usage`, `formality`, `person`, `name`, `title`, `surname`, `given`, `credentials`,
`generation`, `surname-prefix`, `surname-core`, `given-informal`, `nameOrderLocales`;
no match keys `key=value`, multi-key forms beyond single selector; no `.match`
plural + ordinal + case + collation + numeric + `min`, `max`, `step` + `offset`;
no `appendItem`, `list`, `listPattern`, `unit`, `unitFormat`, `measure`, `relative`,
`calendar`, `timeZone`, `dateSkeleton`, `timeSkeleton`, `fallback`, `default`,
`format`, `formatLength`, `pattern`, `path`, `cldr`, `CLDR` data import. Full
CLDR Part 9 + full CLDR conformance not claimed.

**Tests.** `tests/test_suts_sldf_messageformat.c`, rejection `duplicate_message`,
`bad_namespace`, `missing_value`, `missing_id`. Tests simple + escaped + match +
fallback + exact + inheritance + invalid + overflow + no NUL + registry + output
unchanged. Rejection `tests/sldf_xmlc/invalid_messageformat/`.

---

## References

- **UTS #35** — Unicode Locale Data Markup Language (LDML; the user-space
  system this kernel primitive deliberately departs from)
- **RCCR** — Reddit Conlang Code Registry (language and script subtag keys,
  including `lumer` and `kupon`)
- **SUAS-001 (SDF)** — Structural Directional Framing (RTL scope hint)
- **SUAS-005 (SSP)** — System Script Property (script-id hint)
- **SUTS-001 (SUCA)** — SuperUnicode Collation Algorithm (the collation domain
  SLDF seeds)
- **SUTR-0 (SUCS Core)** — the three-space layout, SCP, traps, and Sentinel
- **SUTR-5 (Plugin Lifecycle)** — the neography carve-out and plugin mounting
- **SUTR-8 (SUCPM)** — the RNUR registry space and property tiers
- **SUTR-9 (SUMNLS)** — the Native Math ExtSUCS space
- **SUTR-10 (SUCM)** — the conformance model and the zero-allocation mandate
