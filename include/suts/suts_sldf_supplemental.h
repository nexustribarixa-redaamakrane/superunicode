#ifndef SUTS_SUTS_SLDF_SUPPLEMENTAL_H
#define SUTS_SUTS_SLDF_SUPPLEMENTAL_H

/* SUTS-003 Phase 6 — Supplemental data. CLDR supplemental likelySubtags +
 * weekData, generated offline into immutable C. Freestanding C99; no
 * XML/files/heap. */
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "suts/suts_sldf.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SUTS_SLDF_SUPPLEMENTAL_VERSION_MAJOR 1
#define SUTS_SLDF_SUPPLEMENTAL_VERSION_MINOR 0
#define SUTS_SLDF_SUPPLEMENTAL_VERSION_PATCH 0
#define SUTS_SLDF_SUPPLEMENTAL_MAX_TAG_LEN 63U

typedef struct { const char* from; const char* to; } sldf_likely_subtag_t;

/* Weekday numbering matches SLDF dates: Sunday=0 .. Saturday=6. */
enum {
    SUTS_SLDF_WEEKDAY_SUNDAY = 0,
    SUTS_SLDF_WEEKDAY_MONDAY,
    SUTS_SLDF_WEEKDAY_TUESDAY,
    SUTS_SLDF_WEEKDAY_WEDNESDAY,
    SUTS_SLDF_WEEKDAY_THURSDAY,
    SUTS_SLDF_WEEKDAY_FRIDAY,
    SUTS_SLDF_WEEKDAY_SATURDAY
};

typedef struct {
    const char* territory;
    uint8_t first_day;       /* weekday when present */
    uint8_t min_days;        /* minimum days in first week, when present */
    uint8_t weekend_start;   /* weekday when present */
    uint8_t weekend_end;     /* weekday when present */
    uint8_t has_first_day;
    uint8_t has_min_days;
    uint8_t has_weekend_start;
    uint8_t has_weekend_end;
} sldf_week_data_t;

const char* sldf_supplemental_version_string(void);
const char* sldf_supplemental_data_version(void);
const char* sldf_supplemental_schema_version(void);
size_t sldf_supplemental_likely_subtag_count(void);
const sldf_likely_subtag_t* sldf_supplemental_likely_subtag_at(size_t index);
const sldf_likely_subtag_t* sldf_supplemental_likely_subtag_exact(const char* from);

/* CLDR-style Likely Subtags matching: canonical case + `_`→`-`, exact
 * `from`, truncation of variants/territory/script, language + script,
 * language + territory, language, then `und`. `out` receives canonical target.
 * Returns OVERFLOW, INVALID_ARG, BAD_TAG, or NOT_FOUND. */
suts_sldf_status_t sldf_supplemental_likely_subtags(
    const char* tag, char* out, size_t cap);

size_t sldf_supplemental_week_data_count(void);
const sldf_week_data_t* sldf_supplemental_week_data_at(size_t index);
/* Exact territory lookup. ASCII case-insensitive; `territory` is a CLDR
 * territory code such as "US", "DE", or world "001". Returns NULL when absent
 * or malformed. */
const sldf_week_data_t* sldf_supplemental_week_data_exact(const char* territory);
/* Locale lookup: canonicalizes the locale (`_`->`-`, case, Core aliases),
 * extracts its territory, and falls back to "001" for root, territory-less,
 * unknown, or unlisted territories. Returns NULL only for NULL/malformed. */
const sldf_week_data_t* sldf_supplemental_week_data_for_locale(const char* locale);

typedef struct {
    const char* locale;
    const char* ordering; /* space-separated weekOf* tokens */
} sldf_week_preference_t;

size_t sldf_supplemental_week_preference_count(void);
const sldf_week_preference_t* sldf_supplemental_week_preference_at(size_t index);
const sldf_week_preference_t* sldf_supplemental_week_preference_exact(const char* locale);
/* Canonical locale lookup: exact canonical locale, then language-only,
 * then `und`. Returns NULL only for NULL/malformed locale or no `und`. */
const sldf_week_preference_t* sldf_supplemental_week_preference_for_locale(const char* locale);

enum {
    SUTS_SLDF_NUMBERING_SYSTEM_NUMERIC = 0,
    SUTS_SLDF_NUMBERING_SYSTEM_ALGORITHMIC = 1
};

typedef struct {
    const char* id;
    uint8_t type;        /* SUTS_SLDF_NUMBERING_SYSTEM_* */
    const char* digits;  /* numeric: ten UTF-8 digits; algorithmic: NULL */
    const char* rules;   /* algorithmic: CLDR rules name; numeric: NULL */
} sldf_numbering_system_info_t;

size_t sldf_supplemental_numbering_system_count(void);
const sldf_numbering_system_info_t* sldf_supplemental_numbering_system_at(size_t index);
const sldf_numbering_system_info_t* sldf_supplemental_numbering_system_exact(const char* id);

typedef struct {
    const char* code;
    uint8_t digits;
    uint32_t rounding;
    uint8_t cash_digits;      /* valid when has_cash_digits */
    uint32_t cash_rounding;   /* valid when has_cash_rounding */
    uint8_t has_cash_digits;
    uint8_t has_cash_rounding;
} sldf_currency_fraction_t;

size_t sldf_supplemental_currency_fraction_count(void);
const sldf_currency_fraction_t* sldf_supplemental_currency_fraction_at(size_t index);
/* Exact code lookup (ASCII case-insensitive). */
const sldf_currency_fraction_t* sldf_supplemental_currency_fraction_exact(const char* code);
/* Exact code, falling back to the CLDR `DEFAULT` record. */
const sldf_currency_fraction_t* sldf_supplemental_currency_fraction_for_code(const char* code);

typedef struct {
    const char* key;       /* territory ("US"/"001") or canonical locale ("en-IL") */
    const char* preferred; /* hour-cycle token, e.g. "H"/"h" */
    const char* allowed;   /* space-separated hour-cycle tokens */
} sldf_hour_cycle_t;

size_t sldf_supplemental_hour_cycle_count(void);
const sldf_hour_cycle_t* sldf_supplemental_hour_cycle_at(size_t index);
const sldf_hour_cycle_t* sldf_supplemental_hour_cycle_exact(const char* key);
/* Canonical locale, then territory, then "001". NULL only for malformed. */
const sldf_hour_cycle_t* sldf_supplemental_hour_cycle_for_locale(const char* locale);

typedef struct {
    const char* territory;
    const char* ordering; /* space-separated calendar ids, most preferred first */
} sldf_calendar_preference_t;

size_t sldf_supplemental_calendar_preference_count(void);
const sldf_calendar_preference_t* sldf_supplemental_calendar_preference_at(size_t index);
const sldf_calendar_preference_t* sldf_supplemental_calendar_preference_exact(const char* territory);
/* Territory from canonical locale, falling back to "001". */
const sldf_calendar_preference_t* sldf_supplemental_calendar_preference_for_locale(const char* locale);

typedef struct {
    const char* ancestor;
    const char* descendant;
} sldf_territory_contains_t;

size_t sldf_supplemental_territory_contains_count(void);
const sldf_territory_contains_t* sldf_supplemental_territory_contains_at(size_t index);
/* True when `descendant` is strictly contained in `ancestor` by transitive
 * official CLDR containment. Codes are ASCII case-insensitive; malformed
 * codes return false. Equal codes return false. */
bool sldf_supplemental_territory_contains(const char* ancestor, const char* descendant);

suts_sldf_status_t sldf_supplemental_registry_validate(void);

#ifdef __cplusplus
}
#endif
#endif
