#ifndef SUTS_SUTS_SLDF_NUMBERS_H
#define SUTS_SUTS_SLDF_NUMBERS_H

/* SUTS-003 — System Locale Data & Formatting (SLDF)
 * Phase 3 — Numbers: numbering systems, symbols, patterns, currencies,
 * plural categories, fixed-precision formatting, and numeric inheritance.
 *
 * SLDF Numbers datasets are XML on the build host only. `sldf-xmlc` emits
 * immutable, sorted, statically linked C. The runtime is freestanding C99,
 * performs no allocation, reads no files, and parses no XML.
 *
 * Records are keyed by Phase 1 Core tags. Sparse per-facet values inherit
 * through the Core parent chain. Systems and currencies inherit by matching
 * number-system / currency code. Unknown components are never invented.
 *
 * See docs/suts/SUTS-003-sldf.md, section 12 (Phase 3 — Numbers).
 */

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#include "suts/suts_sldf.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SUTS_SLDF_NUMBERS_SPEC_ID       "SUTS-003"
#define SUTS_SLDF_NUMBERS_VERSION_MAJOR 1
#define SUTS_SLDF_NUMBERS_VERSION_MINOR 0
#define SUTS_SLDF_NUMBERS_VERSION_PATCH 0

#define SUTS_SLDF_NUMBERS_DIGIT_COUNT   10U
#define SUTS_SLDF_NUMBERS_MAX_TAG_LEN   63U

/* ── Numbering systems and symbols ─────────────────────────────────── */

/* Numeric numbering systems contain ten digit codepoints, digit 0 first.
 * Algorithmic numbering systems, CLDR `rules`, and digit-substitution
 * extensions are not represented in Phase 3. */
typedef enum {
    SUTS_SLDF_NUMBER_SYSTEM_NUMERIC = 0
} sldf_number_system_kind_t;

typedef struct {
    const char* id;             /* canonical number-system name, e.g. latn */
    uint8_t     kind;           /* sldf_number_system_kind_t */
    uint8_t     has_digits;
    sucs_ex_char_t digits[SUTS_SLDF_NUMBERS_DIGIT_COUNT]; /* read-only */

    uint8_t     has_decimal;
    sucs_ex_char_t decimal;
    uint8_t     has_group;
    sucs_ex_char_t group;
    uint8_t     has_plus;
    sucs_ex_char_t plus;
    uint8_t     has_minus;
    sucs_ex_char_t minus;
    uint8_t     has_percent;
    sucs_ex_char_t percent;
    uint8_t     has_per_mille;
    sucs_ex_char_t per_mille;
    uint8_t     has_infinity;
    sucs_ex_char_t infinity;

    /* `nan` is a read-only UTF-8 string; SLDF does not invent a one-codepoint
     * Not-a-Number symbol. It is emitted verbatim as output codepoints. */
    const char* nan;

    /* CLDR-style patterns. `#`, `0`, `,`, `.`, `;`, `%`, `‰`, `¤`, `E`
     * have pattern syntax; `{0}` is not used. Literals are UTF-8. */
    const char* decimal_pattern;      /* e.g. "#,##0.###"            */
    const char* percent_pattern;      /* e.g. "#,##0.##%"            */
    const char* scientific_pattern;   /* e.g. "#E0"                  */
    const char* currency_pattern;     /* e.g. "¤#,##0.00"            */
    const char* currency_accounting_pattern; /* optional `(¤#,##0.00)` */

    uint8_t     has_grouping;
    uint8_t     grouping_primary;   /* digits in first (rightmost) group */
    uint8_t     grouping_secondary; /* digits in later groups            */
} sldf_number_system_t;

/* A localized currency display entry keyed by ISO 4217-style `code`.
 * Symbol and name are read-only UTF-8. Symbol replacement output is widened
 * to `sucs_ex_char_t`. `symbol` falls back to `code`; `name` falls back to
 * `symbol`; no rate or numeric conversion is stored. */
typedef struct {
    const char* code;
    const char* symbol;
    const char* name;
} sldf_number_currency_t;

/* One immutable sparse locale record. */
typedef struct {
    const char* tag;
    const char* default_system; /* inherited name, or NULL                */
    const sldf_number_system_t* systems;
    size_t      system_count;
    const sldf_number_currency_t* currencies;
    size_t      currency_count;
} sldf_number_record_t;

/* ── Plural selection ───────────────────────────────────────────────── */

typedef enum {
    SUTS_SLDF_NUMBER_PLURAL_ZERO = 0,
    SUTS_SLDF_NUMBER_PLURAL_ONE,
    SUTS_SLDF_NUMBER_PLURAL_TWO,
    SUTS_SLDF_NUMBER_PLURAL_FEW,
    SUTS_SLDF_NUMBER_PLURAL_MANY,
    SUTS_SLDF_NUMBER_PLURAL_OTHER,
    SUTS_SLDF_NUMBER_PLURAL_COUNT
} sldf_number_plural_category_t;

/* Cardinal integer plural selection for canonical integer `value` (optional
 * leading `-`, then digits; no fraction or exponent). Malformed values,
 * fractional values, unknown locales, and languages without a shipped rule
 * return `OTHER`. Full CLDR rule expressions, ordinals, ranges, and
 * fractional operands are deferred. */
sldf_number_plural_category_t sldf_numbers_plural(
    const char* locale, const char* value);

/* ── Generated-data metadata ───────────────────────────────────────── */
const char* sldf_numbers_version_string(void);
const char* sldf_numbers_data_version(void);
const char* sldf_numbers_schema_version(void);

/* ── Registry and exact lookup ─────────────────────────────────────── */
size_t sldf_numbers_registry_count(void);
const sldf_number_record_t* sldf_numbers_record_at(size_t index);
/* Exact O(1) lookup by canonical Core tag or registered alias; inherited
 * facets are obtained with the accessors below. */
const sldf_number_record_t* sldf_numbers_record(const char* tag);

/* ── Inherited numbering-system facets ─────────────────────────────── */
/* `number_system` NULL or "" selects the inherited default system ("latn"
 * when no record declares one). Unknown names return no data; callers are
 * never redirected to a different system silently. */
const char* sldf_numbers_default_system(const char* locale);

/* Copy inherited ten-digit output for `number_system` into `out_digits`.
 * Returns false when no inherited numeric digits are declared. */
bool sldf_numbers_digits(const char* locale, const char* number_system,
                         sucs_ex_char_t out_digits[SUTS_SLDF_NUMBERS_DIGIT_COUNT]);

sucs_ex_char_t sldf_numbers_decimal_separator(const char* locale,
                                              const char* number_system);
sucs_ex_char_t sldf_numbers_group_separator(const char* locale,
                                            const char* number_system);
sucs_ex_char_t sldf_numbers_plus_sign(const char* locale,
                                      const char* number_system);
sucs_ex_char_t sldf_numbers_minus_sign(const char* locale,
                                       const char* number_system);
sucs_ex_char_t sldf_numbers_percent_sign(const char* locale,
                                         const char* number_system);
sucs_ex_char_t sldf_numbers_per_mille_sign(const char* locale,
                                           const char* number_system);
sucs_ex_char_t sldf_numbers_infinity(const char* locale,
                                     const char* number_system);

/* `nan` read-only UTF-8, or NULL. `format_*` emits its decoded codepoints. */
const char* sldf_numbers_nan(const char* locale, const char* number_system);

const char* sldf_numbers_decimal_pattern(const char* locale,
                                         const char* number_system);
const char* sldf_numbers_percent_pattern(const char* locale,
                                         const char* number_system);
const char* sldf_numbers_scientific_pattern(const char* locale,
                                            const char* number_system);
const char* sldf_numbers_currency_pattern(const char* locale,
                                          const char* number_system);
const char* sldf_numbers_currency_accounting_pattern(
    const char* locale, const char* number_system);

/* Grouping for `number_system`. Returns false and leaves outputs unchanged
 * when no inherited grouping is declared; callers then use 3/3 when rendering
 * a pattern containing `,`. */
bool sldf_numbers_grouping(const char* locale, const char* number_system,
                           uint8_t* primary, uint8_t* secondary);

/* ── Currencies ────────────────────────────────────────────────────── */
/* `code` matching is ASCII case-insensitive. Returns inherited read-only
 * entries; NULL means no localized display data. */
const sldf_number_currency_t* sldf_numbers_currency(const char* locale,
                                                    const char* code);
const char* sldf_numbers_currency_symbol(const char* locale, const char* code);
const char* sldf_numbers_currency_name(const char* locale, const char* code);

/* ── Zero-allocation formatting ────────────────────────────────────── */
/* Output is a NUL-terminated `sucs_ex_char_t` array. `cap` counts total
 * slots including the terminator; `out_len`, when non-NULL, receives the
 * number of output codepoints excluding the terminator. Returns OK,
 * INVALID_ARG (bad value/pattern/args), BAD_TAG, NOT_FOUND (no inherited
 * required numbering-system data), or OVERFLOW (`cap` too small).
 *
 * `value` is a canonical plain decimal literal: optional `-`/`+`, at least one
 * integer or fractional digit, optional `.`, and ASCII digits. No exponent,
 * locale-specific input digits, NaN, or infinity literals are accepted here
 * (see the dedicated special-value APIs). Output precision is determined by
 * inherited patterns: fractional digits beyond pattern `max_frac` are rounded
 * half-even on the exact decimal input (no binary floating point), with carry
 * propagating into the integer part. Use `sldf_numbers_format_decimal_mode`
 * for other modes; rounding increments are not implemented. */
suts_sldf_status_t sldf_numbers_format_decimal(
    const char* locale, const char* number_system, const char* value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);

typedef enum {
    SUTS_SLDF_NUMBER_ROUND_HALF_EVEN = 0, /* default */
    SUTS_SLDF_NUMBER_ROUND_HALF_UP,
    SUTS_SLDF_NUMBER_ROUND_HALF_DOWN,
    SUTS_SLDF_NUMBER_ROUND_DOWN, /* toward zero (truncate) */
    SUTS_SLDF_NUMBER_ROUND_UP    /* away from zero */
} sldf_number_rounding_mode_t;

/* Decimal formatting with an explicit rounding mode at pattern `max_frac`.
 * Invalid mode returns INVALID_ARG. Percent/currency/scientific keep
 * half-even (scientific has its own mantissa rounding). */
suts_sldf_status_t sldf_numbers_format_decimal_mode(
    const char* locale, const char* number_system, const char* value,
    sldf_number_rounding_mode_t mode,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);

suts_sldf_status_t sldf_numbers_format_percent(
    const char* locale, const char* number_system, const char* value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);

/* Per-mille form: decimal pattern with the inherited per-mille sign and
 * ×1000 scale (positive subpattern used when a pattern has `;`). */
suts_sldf_status_t sldf_numbers_format_per_mille(
    const char* locale, const char* number_system, const char* value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);

/* Mode variants of percent/per-mille/currency/accounting. Invalid mode
 * returns INVALID_ARG. The non-mode APIs above remain half-even. */
suts_sldf_status_t sldf_numbers_format_percent_mode(
    const char* locale, const char* number_system, const char* value,
    sldf_number_rounding_mode_t mode,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);
suts_sldf_status_t sldf_numbers_format_per_mille_mode(
    const char* locale, const char* number_system, const char* value,
    sldf_number_rounding_mode_t mode,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);

/* `value` is a plain decimal literal and `currency_code`, when non-NULL,
 * names a currency (for example "USD"). Currency amount is not converted;
 * only localized symbols/names and `¤` / `¤¤` / `¤¤¤` substitution are used. */
suts_sldf_status_t sldf_numbers_format_currency(
    const char* locale, const char* number_system, const char* value,
    const char* currency_code, sucs_ex_char_t* out, size_t cap,
    size_t* out_len);

suts_sldf_status_t sldf_numbers_format_currency_accounting(
    const char* locale, const char* number_system, const char* value,
    const char* currency_code, sucs_ex_char_t* out, size_t cap,
    size_t* out_len);

suts_sldf_status_t sldf_numbers_format_currency_mode(
    const char* locale, const char* number_system, const char* value,
    const char* currency_code, sldf_number_rounding_mode_t mode,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);
suts_sldf_status_t sldf_numbers_format_currency_accounting_mode(
    const char* locale, const char* number_system, const char* value,
    const char* currency_code, sldf_number_rounding_mode_t mode,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);

suts_sldf_status_t sldf_numbers_format_scientific(
    const char* locale, const char* number_system, const char* value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);

/* Special numeric output; NUL-terminated `sucs_ex_char_t`, `cap` includes
 * terminator. `out_len`, when non-NULL, excludes terminator. No output or
 * `out_len` is modified on error. Returns INVALID_ARG/BAD_TAG/NOT_FOUND/
 * OVERFLOW. `sldf_numbers_format_decimal` remains restricted to plain decimal
 * literals; these are separate explicit APIs. */
suts_sldf_status_t sldf_numbers_format_infinity(
    const char* locale, const char* number_system,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);
/* Signed form: `negative != 0` prefixes the inherited minus sign. */
suts_sldf_status_t sldf_numbers_format_infinity_signed(
    const char* locale, const char* number_system, int negative,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);
suts_sldf_status_t sldf_numbers_format_nan(
    const char* locale, const char* number_system,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);

/* Integer convenience form; uses `format_decimal`. */
suts_sldf_status_t sldf_numbers_format_integer(
    const char* locale, const char* number_system, long long value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);

/* ── Consistency checking ──────────────────────────────────────────── */
typedef enum {
    SUTS_SLDF_NUMBERS_VALID_OK = 0,
    SUTS_SLDF_NUMBERS_VALID_BAD_RECORD,
    SUTS_SLDF_NUMBERS_VALID_BAD_TAG,
    SUTS_SLDF_NUMBERS_VALID_BAD_SYSTEM,
    SUTS_SLDF_NUMBERS_VALID_BAD_SYMBOL,
    SUTS_SLDF_NUMBERS_VALID_BAD_PATTERN,
    SUTS_SLDF_NUMBERS_VALID_BAD_GROUPING,
    SUTS_SLDF_NUMBERS_VALID_BAD_CURRENCY,
    SUTS_SLDF_NUMBERS_VALID_BAD_INDEX
} sldf_number_validation_code_t;

typedef struct {
    sldf_number_validation_code_t code;
    size_t      record;
    size_t      detail;
    const char* message;
} sldf_number_validation_t;

suts_sldf_status_t sldf_numbers_registry_validate(
    sldf_number_validation_t* out);

#ifdef __cplusplus
}
#endif

#endif /* SUTS_SUTS_SLDF_NUMBERS_H */
