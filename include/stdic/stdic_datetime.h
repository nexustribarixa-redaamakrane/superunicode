#ifndef STDIC_STDIC_DATETIME_H
#define STDIC_STDIC_DATETIME_H

/* SUStdIClib — locale date/time formatting and proleptic Gregorian
 * calendar arithmetic, delegating to SLDF Dates (SUTS-003 Phase 4).
 *
 * Output is a NUL-terminated sucs_ex_char_t array (cap includes the
 * terminator, *out_len excludes it; unchanged on error), produced from
 * `stdic_datetime_t` values the caller constructs: a broken-down local
 * time with a minute timezone offset. Named time-zone databases,
 * non-Gregorian calendars, relative-date strings, and localized
 * durations are NOT in 0.1.0 (no SLDF data for them yet); see
 * docs/stdic/ROADMAP.md.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "stdic/stdic_types.h"
#include "suts/suts_sldf_dates.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Broken-down datetime. Alias of the SLDF type (same layout). */
typedef sldf_datetime_t stdic_datetime_t;
typedef sldf_date_style_t stdic_date_style_t;
typedef sldf_time_style_t stdic_time_style_t;

/* ── Formatting ───────────────────────────────────────────────────── */
stdic_status_t stdic_datetime_format_date(
    const char* locale, stdic_date_style_t style,
    const stdic_datetime_t* value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);
stdic_status_t stdic_datetime_format_time(
    const char* locale, stdic_time_style_t style,
    const stdic_datetime_t* value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);
stdic_status_t stdic_datetime_format_datetime(
    const char* locale, stdic_date_style_t date_style,
    stdic_time_style_t time_style, const stdic_datetime_t* value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);
/* Render with an explicit SLDF/CLDR-shaped pattern for `locale`. */
stdic_status_t stdic_datetime_format_pattern(
    const char* locale, const char* pattern, const stdic_datetime_t* value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);
stdic_status_t stdic_datetime_format_interval(
    const char* locale, const stdic_datetime_t* start,
    const stdic_datetime_t* end,
    stdic_date_style_t date_style, stdic_time_style_t time_style,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);

/* Localized month/weekday names (SUTF-8 byte strings owned by SLDF's
 * data layer; NULL when the locale chain declares none). Exposed
 * because SLDF owns these strings; SuperUnicode text formatting above
 * returns codepoints. */
const char* stdic_datetime_month_name(const char* locale, size_t month_index,
                                      sldf_date_name_width_t width);
const char* stdic_datetime_weekday_name(const char* locale, size_t weekday,
                                        sldf_date_name_width_t width);

/* ── Calendar arithmetic (proleptic Gregorian) ────────────────────── */
bool stdic_datetime_valid(const stdic_datetime_t* value);
bool stdic_datetime_is_leap_year(int32_t year);
uint8_t stdic_datetime_days_in_month(int32_t year, uint8_t month);
/* Weekday of a local date: 0=Sunday..6=Saturday, -1 when invalid. */
int stdic_datetime_weekday(int32_t year, uint8_t month, uint8_t day);
bool stdic_datetime_add_days(const stdic_datetime_t* value, int64_t days,
                             stdic_datetime_t* out);
bool stdic_datetime_add_months(const stdic_datetime_t* value, int64_t months,
                               stdic_datetime_t* out);
bool stdic_datetime_days_between(const stdic_datetime_t* a,
                                 const stdic_datetime_t* b, int64_t* out);

#ifdef __cplusplus
}
#endif

#endif /* STDIC_STDIC_DATETIME_H */
