#ifndef SUTS_SUTS_SLDF_DATES_H
#define SUTS_SUTS_SLDF_DATES_H

/* SUTS-003 — Phase 4 — Dates: complete Gregorian-calendar locale rendering with
 * localized month/weekday names, eras, AM/PM and extended day periods,
 * inherited date/time patterns, extended pattern fields, calendar math,
 * timezone-offset rendering, combined date-time, intervals, and validation.
 * No XML, files, heap, hidden locale data, or runtime loading. Output is
 * `sucs_ex_char_t`; generated name/pattern strings are read-only UTF-8.
 *
 * Other calendar systems, CLDR-wide supplemental matching, named time-zone
 * databases, and locale coverage are outside this Gregorian module.
 *
 * See docs/suts/SUTS-003-sldf.md, section 13.
 */

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#include "suts/suts_sldf.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SUTS_SLDF_DATES_SPEC_ID       "SUTS-003"
#define SUTS_SLDF_DATES_VERSION_MAJOR 1
#define SUTS_SLDF_DATES_VERSION_MINOR 0
#define SUTS_SLDF_DATES_VERSION_PATCH 0

#define SUTS_SLDF_DATE_MONTH_COUNT    12U
#define SUTS_SLDF_WEEKDAY_COUNT        7U
#define SUTS_SLDF_DATE_NAME_MAX_LEN   63U

typedef enum {
    SUTS_SLDF_DATE_NAME_WIDE = 0,
    SUTS_SLDF_DATE_NAME_ABBREVIATED = 1,
    SUTS_SLDF_DATE_NAME_NARROW = 2,
    SUTS_SLDF_DATE_NAME_WIDTH_COUNT = 3
} sldf_date_name_width_t;

typedef enum {
    SUTS_SLDF_DATE_STYLE_FULL = 0,
    SUTS_SLDF_DATE_STYLE_LONG = 1,
    SUTS_SLDF_DATE_STYLE_MEDIUM = 2,
    SUTS_SLDF_DATE_STYLE_SHORT = 3,
    SUTS_SLDF_DATE_STYLE_COUNT = 4
} sldf_date_style_t;

typedef enum {
    SUTS_SLDF_TIME_STYLE_FULL = 0,
    SUTS_SLDF_TIME_STYLE_LONG = 1,
    SUTS_SLDF_TIME_STYLE_MEDIUM = 2,
    SUTS_SLDF_TIME_STYLE_SHORT = 3,
    SUTS_SLDF_TIME_STYLE_COUNT = 4
} sldf_time_style_t;

typedef struct {
    const char* wide;
    const char* abbreviated;
    const char* narrow;
} sldf_date_name_set_t;

/* `month`: 1..12. `weekday`: 0=Sunday..6=Saturday. */
typedef struct {
    int32_t year;       /* proleptic Gregorian year; no era conversion */
    uint8_t month;      /* 1..12 */
    uint8_t day;        /* 1..days_in_month */
    uint8_t hour;       /* 0..23 */
    uint8_t minute;     /* 0..59 */
    uint8_t second;     /* 0..59; leap seconds deferred */
    uint32_t nanosecond;/* 0..999999999 */
    int32_t timezone_offset_minutes; /* local time - UTC; no named-zone db */
} sldf_datetime_t;

typedef sldf_datetime_t sldf_date_time_t; /* convenience alias */

typedef struct {
    const char* tag;
    const sldf_date_name_set_t* months;    /* 12 or NULL */
    const sldf_date_name_set_t* months_standalone; /* 12 or NULL */
    const sldf_date_name_set_t* weekdays;  /* 7 or NULL  */
    const sldf_date_name_set_t* weekdays_standalone; /* 7 or NULL */
    const sldf_date_name_set_t* quarters;  /* 4 or NULL */
    const sldf_date_name_set_t* quarters_standalone; /* 4 or NULL */
    const char* am; const char* pm;
    const char* era_bce; const char* era_ce; /* abbreviated */
    const char* era_bce_wide; const char* era_ce_wide;
    const char* era_bce_narrow; const char* era_ce_narrow;
    const char* day_midnight; const char* day_noon; const char* day_morning;
    const char* day_afternoon; const char* day_evening; const char* day_night;
    const char* date_full;    const char* date_long;
    const char* date_medium;  const char* date_short;
    const char* time_full;    const char* time_long;
    const char* time_medium;  const char* time_short;
    const char* datetime_full; const char* datetime_long;
    const char* datetime_medium; const char* datetime_short;
} sldf_date_record_t;

/* Generated-data metadata. */
const char* sldf_dates_version_string(void);
const char* sldf_dates_data_version(void);
const char* sldf_dates_schema_version(void);

/* Registry. */
size_t sldf_dates_registry_count(void);
const sldf_date_record_t* sldf_dates_record_at(size_t index);
const sldf_date_record_t* sldf_dates_record(const char* tag);

/* Inherited component access. `index` months 0..11 or weekday 0..6.
 * `width` selects wide / abbreviated / narrow. NULL means no data; no code or
 * English string is invented when inheritance has no value. */
const char* sldf_dates_month_name(const char* locale, size_t month_index,
                                  sldf_date_name_width_t width);
/* Independent CLDR `stand-alone` forms; `format` names remain
 * `sldf_dates_month_name`. Falls back through CLDR-style `stand-alone` ->
 * `format` inheritance when no separate stand-alone value is shipped. */
const char* sldf_dates_month_name_standalone(const char* locale, size_t month_index,
                                             sldf_date_name_width_t width);
const char* sldf_dates_weekday_name(const char* locale, size_t weekday,
                                    sldf_date_name_width_t width);
const char* sldf_dates_weekday_name_standalone(const char* locale, size_t weekday,
                                               sldf_date_name_width_t width);
const char* sldf_dates_quarter_name(const char* locale, size_t quarter_index,
                                    sldf_date_name_width_t width); /* 0..3 */
const char* sldf_dates_quarter_name_standalone(const char* locale, size_t quarter_index,
                                               sldf_date_name_width_t width);
const char* sldf_dates_am(const char* locale);
const char* sldf_dates_pm(const char* locale);
const char* sldf_dates_era_bce(const char* locale); /* Before Common Era */
const char* sldf_dates_era_ce(const char* locale);  /* Common Era */
const char* sldf_dates_era_ad(const char* locale);  /* alias for era_ce */
const char* sldf_dates_era_bc(const char* locale);  /* alias for era_bce */
const char* sldf_dates_era_bce_wide(const char* locale);
const char* sldf_dates_era_ce_wide(const char* locale);
const char* sldf_dates_era_bce_narrow(const char* locale);
const char* sldf_dates_era_ce_narrow(const char* locale);
const char* sldf_dates_era_bce_abbreviated(const char* locale); /* alias era_bce */
const char* sldf_dates_era_ce_abbreviated(const char* locale);  /* alias era_ce */
const char* sldf_dates_day_period(const char* locale,const char* period); /* midnight/noon/morning/... */

const char* sldf_dates_date_pattern(const char* locale, sldf_date_style_t style);
const char* sldf_dates_time_pattern(const char* locale, sldf_time_style_t style);
const char* sldf_dates_datetime_pattern(const char* locale, sldf_date_style_t style);

/* Calendar helpers (proleptic Gregorian). */
bool sldf_dates_is_leap_year(int32_t year);
uint8_t sldf_dates_days_in_month(int32_t year, uint8_t month);
uint16_t sldf_dates_days_in_year(int32_t year); /* 365 or 366 */
/* Returns 1..366, or -1 when month/day is not a valid Gregorian date. */
int sldf_dates_day_of_year(int32_t year, uint8_t month, uint8_t day);
/* ISO-8601 week date for a valid Gregorian date. Returns false and leaves
 * outputs unchanged for invalid dates or NULL outputs. */
bool sldf_dates_iso_week(int32_t year, uint8_t month, uint8_t day,
                         int32_t* week_year, int* week);
/* Weekday occurrence within the month (1..5), or -1 for an invalid date. */
int sldf_dates_weekday_of_month(int32_t year, uint8_t month, uint8_t day);
/* ISO weeks in the week-year (52 or 53). */
uint8_t sldf_dates_iso_weeks_in_year(int32_t year);
/* ISO weekday: Monday=1 .. Sunday=7, or -1 for an invalid date. */
int sldf_dates_iso_weekday(int32_t year, uint8_t month, uint8_t day);
/* Calendar arithmetic on the date component (time/tz preserved by add).
 * Both return false and leave outputs unchanged for invalid dates/NULL, or
 * when the result year would leave the int32 range. `days_between` is
 * date-only civil days (b - a), ignoring time-of-day. */
bool sldf_dates_add_days(const sldf_datetime_t* value, int64_t delta_days,
                         sldf_datetime_t* out);
bool sldf_dates_days_between(const sldf_datetime_t* a,
                             const sldf_datetime_t* b, int64_t* out_days);
/* Month arithmetic clamps the day to the target month's last day
 * (Jan 31 + 1 month -> Feb 28/29). Years delegate via months. Both return
 * false and leave `out` unchanged for invalid input or int32 year overflow. */
bool sldf_dates_add_months(const sldf_datetime_t* value, int64_t delta_months,
                           sldf_datetime_t* out);
bool sldf_dates_add_years(const sldf_datetime_t* value, int64_t delta_years,
                          sldf_datetime_t* out);
/* Proleptic Julian calendar <-> Gregorian conversion (same absolute day).
 * Historical adoption cutovers are NOT modeled. Outputs unchanged on
 * invalid date/NULL. Time/tz fields are copied from the source datetime
 * for the datetime-based year/month/day forms below. */
bool sldf_dates_gregorian_to_julian(int32_t year, uint8_t month, uint8_t day,
                                    int32_t* out_year, uint8_t* out_month,
                                    uint8_t* out_day);
bool sldf_dates_julian_to_gregorian(int32_t year, uint8_t month, uint8_t day,
                                    int32_t* out_year, uint8_t* out_month,
                                    uint8_t* out_day);
/* ISO week date <-> Gregorian date. Outputs unchanged on invalid input. */
bool sldf_dates_to_iso_week_date(int32_t year, uint8_t month, uint8_t day,
                                 int32_t* iso_year, uint8_t* iso_week,
                                 uint8_t* iso_weekday);
bool sldf_dates_from_iso_week_date(int32_t iso_year, uint8_t iso_week,
                                   uint8_t iso_weekday,
                                   int32_t* out_year, uint8_t* out_month,
                                   uint8_t* out_day);
bool sldf_dates_valid(const sldf_datetime_t* value);
int  sldf_dates_weekday(int32_t year, uint8_t month, uint8_t day); /* 0=Sun */

/* Formatting. CLDR-shaped pattern renderer (not XML pattern language).
 * `pattern` uses CLDR field letters and `'` quoting. Supported fields:
 *   G era; y/u/Y year; M/L month; d day; D day-of-year; E/e/c weekday;
 *   Q/q quarter; a/b/B day period; h/H/k/K hour; m minute; s second;
 *   S fraction; A milliseconds-in-day; w/W week; F weekday-of-month;
 *   g modified-julian-day; z/Z/X/x/O/V/v timezone offset + UTC name.
 * `''` emits a quote inside quotes; unlisted letters are rejected. `G`
 * renders BC/AD; `u` renders astronomical year; `y` renders era year.
 * Output `cap` counts `sucs_ex_char_t` slots including NUL. `out_len`, if
 * non-NULL, receives codepoints excluding NUL. Returns OK, INVALID_ARG,
 * BAD_TAG, NOT_FOUND, OVERFLOW. */
suts_sldf_status_t sldf_dates_format_pattern(
    const char* locale, const char* pattern, const sldf_datetime_t* value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);

suts_sldf_status_t sldf_dates_format_date(
    const char* locale, sldf_date_style_t style, const sldf_datetime_t* value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);

suts_sldf_status_t sldf_dates_format_time(
    const char* locale, sldf_time_style_t style, const sldf_datetime_t* value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);

/* Date + time combined with inherited `datetime_*` patterns. `{0}` is time,
 * `{1}` is date; inherited CLDR-style patterns choose separators/order.
 * Date/time styles select component patterns. Full named-zone formatting is
 * not added. */
suts_sldf_status_t sldf_dates_format_datetime(
    const char* locale, sldf_date_style_t date_style,
    sldf_time_style_t time_style, const sldf_datetime_t* value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);

/* Render `start`..`end` on the same Gregorian day using compact interval
 * formatting. Both endpoints share `start`'s calendar fields except time;
 * caller guarantees `end` is later. `pattern` selects which inherited
 * date/time patterns are used. When dates differ, this renders full start
 * `format_datetime` + ` - ` + full end `format_datetime`. */
suts_sldf_status_t sldf_dates_format_interval(
    const char* locale, const sldf_datetime_t* start,
    const sldf_datetime_t* end, sldf_date_style_t date_style,
    sldf_time_style_t time_style, sucs_ex_char_t* out, size_t cap,
    size_t* out_len);

/* ── Consistency checking ──────────────────────────────────────────── */
typedef enum {
    SUTS_SLDF_DATE_VALID_OK = 0,
    SUTS_SLDF_DATE_VALID_BAD_RECORD,
    SUTS_SLDF_DATE_VALID_BAD_TAG,
    SUTS_SLDF_DATE_VALID_BAD_NAME,
    SUTS_SLDF_DATE_VALID_BAD_PATTERN,
    SUTS_SLDF_DATE_VALID_BAD_INDEX
} sldf_date_validation_code_t;

typedef struct {
    sldf_date_validation_code_t code;
    size_t record;
    const char* message;
} sldf_date_validation_t;

suts_sldf_status_t sldf_dates_registry_validate(sldf_date_validation_t* out);

#ifdef __cplusplus
}
#endif

#endif /* SUTS_SUTS_SLDF_DATES_H */
