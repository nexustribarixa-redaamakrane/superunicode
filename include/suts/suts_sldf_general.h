#ifndef SUTS_SUTS_SLDF_GENERAL_H
#define SUTS_SUTS_SLDF_GENERAL_H

/* SUTS-003 — System Locale Data & Formatting (SLDF)
 * Phase 2 — General locale data: display names, layout, exemplars, delimiters,
 * list patterns, measurement units, annotations, and context transforms.
 *
 * General data is compiled offline by `sldf-xmlc` from data/sldf/general/ into
 * immutable, statically linked C structures. The runtime never parses XML,
 * never touches a file system, and never allocates.
 *
 * General records are keyed by a Phase 1 Core locale tag. Every effective
 * lookup walks the Core parent chain, so a regional record (for example
 * `en-US`) inherits from its language record (`en`) and ultimately from
 * `root`. The data is sparse: a record carries only the facets it declares.
 *
 * See docs/suts/SUTS-003-sldf.md, section 11 (Phase 2 — General locale data).
 */

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#include "suts/suts_sldf.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SUTS_SLDF_GENERAL_SPEC_ID       "SUTS-003"
#define SUTS_SLDF_GENERAL_VERSION_MAJOR 1
#define SUTS_SLDF_GENERAL_VERSION_MINOR 0
#define SUTS_SLDF_GENERAL_VERSION_PATCH 0

/* ── Display-name kinds ─────────────────────────────────────────────── */
typedef enum {
    SUTS_SLDF_GENERAL_NAME_LANGUAGE  = 0,
    SUTS_SLDF_GENERAL_NAME_SCRIPT    = 1,
    SUTS_SLDF_GENERAL_NAME_TERRITORY = 2,
    SUTS_SLDF_GENERAL_NAME_VARIANT   = 3,
    SUTS_SLDF_GENERAL_NAME_KIND_COUNT = 4
} sldf_general_name_kind_t;

/* One localized display name, keyed by a canonical language, script,
 * territory, or variant code. Both strings point into read-only data. */
typedef struct {
    const char* code;
    const char* name;
} sldf_general_name_t;

/* ── Layout and measurement ─────────────────────────────────────────── */
typedef enum {
    SUTS_SLDF_GENERAL_TEXT_LTR = 0,
    SUTS_SLDF_GENERAL_TEXT_RTL = 1
} sldf_general_text_direction_t;

typedef enum {
    SUTS_SLDF_GENERAL_ORIENT_HORIZONTAL = 0,
    SUTS_SLDF_GENERAL_ORIENT_VERTICAL   = 1
} sldf_general_line_orientation_t;

typedef enum {
    SUTS_SLDF_GENERAL_MEASUREMENT_METRIC = 0,
    SUTS_SLDF_GENERAL_MEASUREMENT_US     = 1,
    SUTS_SLDF_GENERAL_MEASUREMENT_UK     = 2
} sldf_general_measurement_system_t;

/* ── Exemplar sets ──────────────────────────────────────────────────── */
typedef enum {
    SUTS_SLDF_GENERAL_EXEMPLAR_MAIN        = 0,
    SUTS_SLDF_GENERAL_EXEMPLAR_AUXILIARY   = 1,
    SUTS_SLDF_GENERAL_EXEMPLAR_PUNCTUATION = 2,
    SUTS_SLDF_GENERAL_EXEMPLAR_NUMBERS     = 3,
    SUTS_SLDF_GENERAL_EXEMPLAR_INDEX       = 4,
    SUTS_SLDF_GENERAL_EXEMPLAR_TYPE_COUNT  = 5
} sldf_general_exemplar_type_t;

/* A sorted, de-duplicated set of codepoints. `codepoints` points into
 * read-only generated data; membership is a binary search. */
typedef struct {
    const sucs_ex_char_t* codepoints;
    size_t                count;
    uint8_t               type; /* sldf_general_exemplar_type_t */
} sldf_general_exemplar_t;

/* ── Delimiters, list patterns, units, annotations ──────────────────── */
typedef struct {
    const char* start;
    const char* end;
    const char* alternate_start;
    const char* alternate_end;
    const char* list_separator;
} sldf_general_delimiters_t;

/* Start/middle/end patterns use `{0}` for the accumulated value and `{1}` for
 * the next item. */
typedef struct {
    const char* start;
    const char* middle;
    const char* end;
} sldf_general_list_patterns_t;

/* A localized unit name and a pattern that places the number with `{0}`. */
typedef struct {
    const char* code;
    const char* display_name;
    const char* pattern;
} sldf_general_unit_t;

/* A category-to-unit default, e.g. length -> "meter". */
typedef struct {
    const char* category;
    const char* unit;
} sldf_general_unit_preference_t;

/* A character label keyed by codepoint, e.g. U+0041 -> "Latin capital A". */
typedef struct {
    sucs_ex_char_t codepoint;
    const char*    label;
} sldf_general_annotation_t;

/* ── Context transforms ─────────────────────────────────────────────── */
typedef enum {
    SUTS_SLDF_GENERAL_CONTEXT_UI_LIST_OR_MENU = 0,
    SUTS_SLDF_GENERAL_CONTEXT_STAND_ALONE     = 1,
    SUTS_SLDF_GENERAL_CONTEXT_COUNT           = 2
} sldf_general_context_t;

typedef enum {
    SUTS_SLDF_GENERAL_TRANSFORM_NONE      = 0,
    SUTS_SLDF_GENERAL_TRANSFORM_TITLECASE = 1,
    SUTS_SLDF_GENERAL_TRANSFORM_UPPERCASE = 2,
    SUTS_SLDF_GENERAL_TRANSFORM_LOWERCASE = 3
} sldf_general_context_transform_t;

/* ── Compiled General record ────────────────────────────────────────── */
/* One immutable record per locale that declares General data. The tag is a
 * canonical Phase 1 Core tag; all strings and arrays point into read-only
 * generated data and must never be freed. Facets that are absent are NULL or
 * zero; the runtime inherits them from the Core parent chain. */
typedef struct {
    const char*                         tag;
    const char*                         locale_pattern;
    const char*                         script_pattern;
    const char*                         territory_pattern;
    const char*                         variant_pattern;
    const sldf_general_name_t*          languages;
    size_t                              language_count;
    const sldf_general_name_t*          scripts;
    size_t                              script_count;
    const sldf_general_name_t*          territories;
    size_t                              territory_count;
    const sldf_general_name_t*          variants;
    size_t                              variant_count;
    uint8_t                             has_direction;
    uint8_t                             direction;
    uint8_t                             has_orientation;
    uint8_t                             orientation;
    uint8_t                             has_measurement;
    uint8_t                             measurement;
    const sldf_general_exemplar_t*      exemplars;
    size_t                              exemplar_count;
    const sldf_general_delimiters_t*    delimiters;
    const sldf_general_list_patterns_t* list_patterns;
    const sldf_general_unit_t*          units;
    size_t                              unit_count;
    const sldf_general_unit_preference_t* unit_preferences;
    size_t                              unit_preference_count;
    const sldf_general_annotation_t*    annotations;
    size_t                              annotation_count;
    uint8_t                             context_set; /* bit per context */
    uint8_t                             context_ui_list_or_menu;
    uint8_t                             context_stand_alone;
} sldf_general_record_t;

/* ── Generated-data metadata ────────────────────────────────────────── */
const char* sldf_general_version_string(void);
const char* sldf_general_data_version(void);
const char* sldf_general_schema_version(void);

/* ── Registry and exact lookup ──────────────────────────────────────── */
size_t sldf_general_registry_count(void);
const sldf_general_record_t* sldf_general_record_at(size_t index);

/* Exact lookup by a Phase 1 Core identifier or alias. A tag that is
 * well-formed but has no General record returns NULL; use the effective
 * accessors below for inherited data. O(1). */
const sldf_general_record_t* sldf_general_record(const char* tag);

/* ── Display names ──────────────────────────────────────────────────── */
/* The inherited display-name entry for `code`, or NULL. The returned pointer
 * is stable read-only data. */
const sldf_general_name_t* sldf_general_name_entry(
    const char* locale, sldf_general_name_kind_t kind, const char* code);

/* The inherited display name for `code`, or NULL when none is declared. */
const char* sldf_general_display_name(
    const char* locale, sldf_general_name_kind_t kind, const char* code);

/* The inherited locale/component pattern, or NULL. */
const char* sldf_general_locale_pattern(const char* locale);
const char* sldf_general_script_pattern(const char* locale);
const char* sldf_general_territory_pattern(const char* locale);
const char* sldf_general_variant_pattern(const char* locale);

/* Compose a localized display name for `target_locale`, e.g.
 * `sldf_general_format_locale("en", "de-DE", buf, cap)` yields
 * "German (Germany)". The target need not be a compiled Core record; its
 * subtags are parsed structurally. Returns OK, INVALID_ARG, BAD_TAG,
 * NOT_FOUND (no display locale), or OVERFLOW. */
suts_sldf_status_t sldf_general_format_locale(
    const char* display_locale, const char* target_locale,
    char* out, size_t cap);

/* ── Segmentation (SUAS-006 STS engine) ─────────────────────────────── */
typedef enum {
    SUTS_SLDF_SEG_GRAPHEME = 0,
    SUTS_SLDF_SEG_WORD = 1,
    SUTS_SLDF_SEG_SENTENCE = 2
} sldf_general_segment_level_t;

/* Segment `text[0..len)` at `level` using the SUAS-006 STS engine.
 * `out_offsets` receives segment-start offsets in 1..len (len included as
 * the end sentinel when len > 0); `out_count` receives their number and is
 * unchanged on error. Locale is validated/canonicalized (unknown valid
 * locales fall back like other General APIs); STS rules are not yet
 * locale-tailored. Returns OK, INVALID_ARG, BAD_TAG, NOT_FOUND, or OVERFLOW
 * when `cap` cannot hold every boundary. Empty text yields count 0. */
suts_sldf_status_t sldf_general_segment_boundaries(
    const char* locale, sldf_general_segment_level_t level,
    const sucs_ex_char_t* text, size_t len,
    size_t* out_offsets, size_t cap, size_t* out_count);

/* ── Layout, measurement, and context ───────────────────────────────── */
sldf_general_text_direction_t      sldf_general_text_direction(const char* locale);
sldf_general_line_orientation_t    sldf_general_line_orientation(const char* locale);
sldf_general_measurement_system_t  sldf_general_measurement_system(const char* locale);
sldf_general_context_transform_t   sldf_general_context_transform(
    const char* locale, sldf_general_context_t context);

/* Apply the locale's inherited context transform to `in` (byte string with
 * embedded NUL-terminated copy; length from strlen). Case mapping is
 * ASCII-only: non-ASCII bytes pass through unchanged. Titlecase uppercases
 * the first ASCII letter of each word and lowercases the rest of the word.
 * Output is NUL-terminated in `out` (`cap` includes terminator); on error
 * `out` is unchanged. Returns OK/INVALID_ARG/BAD_TAG/NOT_FOUND/OVERFLOW. */
suts_sldf_status_t sldf_general_apply_context_transform(
    const char* locale, sldf_general_context_t context,
    const char* in, char* out, size_t cap);

/* ── Exemplars, delimiters, lists, units, annotations ───────────────── */
const sldf_general_exemplar_t* sldf_general_exemplar(
    const char* locale, sldf_general_exemplar_type_t type);
bool sldf_general_exemplar_contains(
    const char* locale, sldf_general_exemplar_type_t type, sucs_ex_char_t codepoint);

const sldf_general_delimiters_t* sldf_general_delimiters(const char* locale);
const sldf_general_list_patterns_t* sldf_general_list_patterns(const char* locale);

const sldf_general_unit_t* sldf_general_unit(const char* locale, const char* code);
const char* sldf_general_unit_preference(const char* locale, const char* category);

const char* sldf_general_annotation(const char* locale, sucs_ex_char_t codepoint);

/* Join `count` strings with the inherited list patterns. The caller owns
 * `out`; no heap is used. Returns OK, INVALID_ARG, NOT_FOUND (no list
 * patterns), or OVERFLOW. */
suts_sldf_status_t sldf_general_list_join(
    const char* locale, const char* const* items, size_t count,
    char* out, size_t cap);

/* ── Consistency checking ───────────────────────────────────────────── */
typedef enum {
    SUTS_SLDF_GENERAL_VALID_OK = 0,
    SUTS_SLDF_GENERAL_VALID_BAD_RECORD,
    SUTS_SLDF_GENERAL_VALID_BAD_TAG,
    SUTS_SLDF_GENERAL_VALID_BAD_NAME,
    SUTS_SLDF_GENERAL_VALID_BAD_PATTERN,
    SUTS_SLDF_GENERAL_VALID_BAD_EXEMPLAR,
    SUTS_SLDF_GENERAL_VALID_BAD_DELIMITER,
    SUTS_SLDF_GENERAL_VALID_BAD_LIST,
    SUTS_SLDF_GENERAL_VALID_BAD_UNIT,
    SUTS_SLDF_GENERAL_VALID_BAD_PREFERENCE,
    SUTS_SLDF_GENERAL_VALID_BAD_ANNOTATION,
    SUTS_SLDF_GENERAL_VALID_BAD_CONTEXT,
    SUTS_SLDF_GENERAL_VALID_BAD_INDEX
} sldf_general_validation_code_t;

typedef struct {
    sldf_general_validation_code_t code;
    size_t                         record;  /* offending record, or (size_t)-1 */
    const char*                    message;
} sldf_general_validation_t;

suts_sldf_status_t sldf_general_registry_validate(
    sldf_general_validation_t* out);

#ifdef __cplusplus
}
#endif

#endif /* SUTS_SUTS_SLDF_GENERAL_H */
