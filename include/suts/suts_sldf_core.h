#ifndef SUTS_SUTS_SLDF_CORE_H
#define SUTS_SUTS_SLDF_CORE_H

/* SUTS-003 — System Locale Data & Formatting (SLDF)
 * Phase 1 — Core locale identity, inheritance, matching, and registration.
 *
 * This header is the public interface of the compiled Core locale registry.
 * Core locale records are generated offline by `sldf-xmlc` from the SLDF XML
 * datasets in data/sldf/core/ and compiled into immutable, statically linked C
 * structures. The runtime never parses XML, never touches a file system, and
 * never allocates.
 *
 * The legacy binary formatting API in suts_sldf.h is unchanged. A Core record
 * bridges to its formatting block through `formatting_tag`; the helper
 * sldf_locale_formatting() resolves that reference in the existing O(1) RCCR
 * index. Core inheritance is therefore available to the number, date, and
 * collation domains without changing their public ABI.
 *
 * See docs/suts/SUTS-003-sldf.md, section 10 (Phase 1 — Core locale data).
 */

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#include "suts/suts_sldf.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ── Core limits ──────────────────────────────────────────────────────
 * These limits are deliberately larger than SUTS_SLDF_MAX_TAG_LEN because a
 * Core locale identifier is a general BCP 47-style key, while the legacy
 * formatting table keeps its historical 15-byte key. The compiler enforces
 * the smaller limit on a formatting reference, so a Core record can always
 * bridge into the legacy table. */
#define SUTS_SLDF_CORE_MAX_TAG_LEN       64U
#define SUTS_SLDF_CORE_MAX_LANGUAGE_LEN   8U
#define SUTS_SLDF_CORE_MAX_SCRIPT_LEN     4U
#define SUTS_SLDF_CORE_MAX_TERRITORY_LEN  3U
#define SUTS_SLDF_CORE_MAX_VARIANTS       3U
#define SUTS_SLDF_CORE_MAX_VARIANT_LEN    8U

/* ── Locale identifier ────────────────────────────────────────────────
 * A parsed SLDF locale identifier. Phase 1 supports the RCCR subset of
 * BCP 47: language[-Script][-Territory][-variant]*, with no extensions,
 * private-use singletons, or grandfathered tags. The `root` identifier is
 * represented by `is_root` with empty subtag fields.
 *
 * Empty strings mean "absent". Variants are stored in canonical
 * lexicographic order, so formatting the structure is deterministic. */
typedef struct {
    char    language[SUTS_SLDF_CORE_MAX_LANGUAGE_LEN + 1U]; /* lowercase, e.g. "en" */
    char    script[SUTS_SLDF_CORE_MAX_SCRIPT_LEN + 1U];     /* titlecase, e.g. "Latn" */
    char    territory[SUTS_SLDF_CORE_MAX_TERRITORY_LEN + 1U]; /* uppercase, e.g. "US" */
    char    variants[SUTS_SLDF_CORE_MAX_VARIANTS]
                    [SUTS_SLDF_CORE_MAX_VARIANT_LEN + 1U];
    uint8_t variant_count;
    uint8_t is_root;
} sldf_locale_id_t;

/* ── Locale metadata ──────────────────────────────────────────────────
 * `status` and `source` are inherited through the locale parent chain unless
 * a locale file overrides them. They are intentionally small enums so the
 * generated record stays a fixed-size, byte-aligned structure. */
typedef enum {
    SUTS_SLDF_LOCALE_STATUS_REGULAR      = 0,
    SUTS_SLDF_LOCALE_STATUS_DEPRECATED   = 1,
    SUTS_SLDF_LOCALE_STATUS_GRANDFATHERED = 2,
    SUTS_SLDF_LOCALE_STATUS_PRIVATE_USE  = 3
} sldf_locale_status_t;

typedef enum {
    SUTS_SLDF_LOCALE_SOURCE_REFERENCE = 0,
    SUTS_SLDF_LOCALE_SOURCE_CONLANG   = 1,
    SUTS_SLDF_LOCALE_SOURCE_PLUGIN    = 2
} sldf_locale_source_t;

/* ── Compiled Core record ─────────────────────────────────────────────
 * One immutable record per generated locale. All string pointers point into
 * read-only string literals in the generated translation unit; none may be
 * freed. `parent` is an index into the generated record table, or -1 for the
 * root record. `depth` is the number of parent links (root = 0). */
typedef struct {
    const char*        tag;             /* canonical identifier, NUL-terminated */
    const char*        parent_tag;      /* parent identifier, or "" for root    */
    int16_t            parent;          /* parent record index, or -1           */
    sldf_locale_id_t   id;              /* parsed, canonicalized identity       */
    uint8_t            status;          /* sldf_locale_status_t                 */
    uint8_t            source;          /* sldf_locale_source_t                 */
    uint8_t            depth;           /* inheritance depth                    */
    uint8_t            has_formatting;  /* 1 = formatting_tag is usable         */
    const char*        formatting_tag;  /* legacy formatting block, or NULL     */
    const char* const* aliases;         /* canonical alias tags, or NULL        */
    uint8_t            alias_count;
} sldf_locale_record_t;

/* ── Validation result ────────────────────────────────────────────────
 * sldf_locale_registry_validate() checks the generated registry at run time.
 * The compiler performs the same checks offline; this entry point protects a
 * system that links a generated translation unit from another build. */
typedef enum {
    SUTS_SLDF_LOCALE_VALID_OK = 0,
    SUTS_SLDF_LOCALE_VALID_BAD_RECORD,
    SUTS_SLDF_LOCALE_VALID_BAD_TAG,
    SUTS_SLDF_LOCALE_VALID_BAD_PARENT,
    SUTS_SLDF_LOCALE_VALID_PARENT_CYCLE,
    SUTS_SLDF_LOCALE_VALID_BAD_ALIAS,
    SUTS_SLDF_LOCALE_VALID_ALIAS_COLLISION,
    SUTS_SLDF_LOCALE_VALID_BAD_FORMATTING_REFERENCE,
    SUTS_SLDF_LOCALE_VALID_BAD_INDEX,
    SUTS_SLDF_LOCALE_VALID_DUPLICATE_TAG
} sldf_locale_validation_code_t;

typedef struct {
    sldf_locale_validation_code_t code;
    size_t                        record;  /* offending record, or (size_t)-1 */
    const char*                   message; /* static human-readable detail    */
} sldf_locale_validation_t;

/* ── Generated-data metadata ────────────────────────────────────────── */
/* Semantic version of this Core runtime module. */
const char* sldf_locale_core_version_string(void);

/* The data-version and schema-version attributes of the compiled dataset. */
const char* sldf_locale_data_version(void);
const char* sldf_locale_schema_version(void);

/* ── Identifier helpers ─────────────────────────────────────────────── */
/* True when `tag` is a well-formed Phase 1 SLDF locale identifier. This is
 * stricter than sldf_is_valid_tag() for the legacy table: it enforces the
 * BCP 47 language/script/territory/variant shapes and the 63-byte Core key
 * limit. It is case-insensitive. */
bool sldf_locale_id_valid(const char* tag);

/* Parse a tag into canonical subtag fields. Returns OK, or
 * SUTS_SLDF_ERR_BAD_TAG / SUTS_SLDF_ERR_INVALID_ARG. */
suts_sldf_status_t sldf_locale_id_parse(const char* tag,
                                        sldf_locale_id_t* out);

/* Format parsed fields in canonical form. Returns OK or
 * SUTS_SLDF_ERR_OVERFLOW when `cap` is too small. */
suts_sldf_status_t sldf_locale_id_format(const sldf_locale_id_t* id,
                                         char* out, size_t cap);

/* Canonicalize a tag (language lowercase, script titlecase, territory
 * uppercase, variants lowercased and sorted) and resolve registered aliases.
 * An unregistered but structurally valid tag is returned in canonical form.
 * Returns OK, BAD_TAG, INVALID_ARG, or OVERFLOW. */
suts_sldf_status_t sldf_locale_canonicalize(const char* tag,
                                            char* out, size_t cap);

/* The immediate structural parent of `tag`: the last variant is removed
 * first, then the territory, then the script, and finally the language (which
 * yields "root"). Root has no parent and returns SUTS_SLDF_NOT_FOUND. This is
 * SLDF's locale truncation rule; it does not consult supplemental data. */
suts_sldf_status_t sldf_locale_parent_tag(const char* tag,
                                          char* out, size_t cap);

/* True when canonical `ancestor` is `descendant` itself or appears in its
 * structural truncation chain (variants -> territory -> script -> language
 * -> root). Both tags are canonicalized first (`_`->`-`, case, aliases);
 * malformed/NULL inputs return false. `root` ancestors everything except
 * nothing; every valid non-root tag has `root` as an ancestor. */
bool sldf_locale_is_ancestor(const char* ancestor, const char* descendant);

/* ── Registry and lookup ────────────────────────────────────────────── */
/* Number of compiled Core records (O(1)). */
size_t sldf_locale_registry_count(void);

/* Stable pointer to record `index`, or NULL when out of range (O(1)). Records
 * are emitted in byte-wise ascending canonical-tag order. */
const sldf_locale_record_t* sldf_locale_record_at(size_t index);

/* Exact O(1) lookup of a canonical identifier or a registered alias. The
 * query is canonicalized before the generated FNV-1a index is probed. Returns
 * a stable pointer into read-only memory, or NULL. */
const sldf_locale_record_t* sldf_locale_lookup(const char* tag);

/* Best available record for a desired identifier. Exact matches win; then a
 * deterministic specificity score selects the closest registered locale,
 * with the root record as the final fallback. Returns NULL only for a
 * malformed desired tag or an empty registry. O(n) in the registry size. */
const sldf_locale_record_t* sldf_locale_best_match(const char* tag);

/* Match a desired identifier against a caller-supplied array of tags and
 * return the best index, or -1 when the desired tag is malformed or no
 * candidate is compatible. The root fallback is not added implicitly. */
int sldf_locale_match(const char* desired,
                      const char* const* available, size_t count);

/* Immediate parent record, or NULL for root / a detached record. */
const sldf_locale_record_t* sldf_locale_parent_record(
    const sldf_locale_record_t* record);

/* ── Formatting bridge ──────────────────────────────────────────────── */
/* The legacy binary formatting block named by this record's effective
 * formatting tag, or NULL when the record has no formatting data or the
 * referenced block is absent. */
const sldf_locale_t* sldf_locale_formatting(
    const sldf_locale_record_t* record);

/* Resolve a desired tag to the first formatting block in its inherited
 * parent chain. For example, "de-AT" matches the "de" Core record whose
 * language default points at the "de-DE" formatting block. Returns NULL when
 * no chain member carries formatting data. */
const sldf_locale_t* sldf_locale_resolve_formatting(const char* tag);

/* ── Consistency checking ───────────────────────────────────────────── */
/* Validate the generated registry: canonical tags, parsed identity fields,
 * record order, unique keys, parent links, acyclic inheritance, alias
 * placement, the generated index, and every formatting reference. Returns
 * SUTS_SLDF_OK, or SUTS_SLDF_ERR_INVALID_DATA with `out` (when non-NULL)
 * describing the first failure. */
suts_sldf_status_t sldf_locale_registry_validate(sldf_locale_validation_t* out);

/* Static names for the status/source enums ("regular", "conlang", ...). */
const char* sldf_locale_status_name(uint8_t status);
const char* sldf_locale_source_name(uint8_t source);

#ifdef __cplusplus
}
#endif

#endif /* SUTS_SUTS_SLDF_CORE_H */
