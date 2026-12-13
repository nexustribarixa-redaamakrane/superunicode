/* SUStdIClib — date/time over SLDF Dates (SUTS-003 Phase 4). */

#include "stdic/stdic_datetime.h"

static stdic_status_t map_sldf(suts_sldf_status_t st)
{
    switch (st) {
    case SUTS_SLDF_OK:                return STDIC_OK;
    case SUTS_SLDF_NOT_FOUND:         return STDIC_NOT_FOUND;
    case SUTS_SLDF_ERR_BAD_TAG:       return STDIC_ERR_BAD_TAG;
    case SUTS_SLDF_ERR_OVERFLOW:      return STDIC_ERR_BUFFER_TOO_SMALL;
    case SUTS_SLDF_ERR_INVALID_DATA:  return STDIC_ERR_INVALID_DATA;
    default:                          return STDIC_ERR_INVALID_ARG;
    }
}

stdic_status_t stdic_datetime_format_date(
    const char* locale, stdic_date_style_t style,
    const stdic_datetime_t* value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    if (!locale || !value || !out) return STDIC_ERR_INVALID_ARG;
    return map_sldf(sldf_dates_format_date(locale, style, value,
                                           out, cap, out_len));
}

stdic_status_t stdic_datetime_format_time(
    const char* locale, stdic_time_style_t style,
    const stdic_datetime_t* value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    if (!locale || !value || !out) return STDIC_ERR_INVALID_ARG;
    return map_sldf(sldf_dates_format_time(locale, style, value,
                                           out, cap, out_len));
}

stdic_status_t stdic_datetime_format_datetime(
    const char* locale, stdic_date_style_t date_style,
    stdic_time_style_t time_style, const stdic_datetime_t* value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    if (!locale || !value || !out) return STDIC_ERR_INVALID_ARG;
    return map_sldf(sldf_dates_format_datetime(locale, date_style, time_style,
                                               value, out, cap, out_len));
}

stdic_status_t stdic_datetime_format_pattern(
    const char* locale, const char* pattern, const stdic_datetime_t* value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    if (!locale || !pattern || !value || !out) return STDIC_ERR_INVALID_ARG;
    return map_sldf(sldf_dates_format_pattern(locale, pattern, value,
                                              out, cap, out_len));
}

stdic_status_t stdic_datetime_format_interval(
    const char* locale, const stdic_datetime_t* start,
    const stdic_datetime_t* end,
    stdic_date_style_t date_style, stdic_time_style_t time_style,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    if (!locale || !start || !end || !out) return STDIC_ERR_INVALID_ARG;
    return map_sldf(sldf_dates_format_interval(locale, start, end, date_style,
                                               time_style, out, cap, out_len));
}

const char* stdic_datetime_month_name(const char* locale, size_t month_index,
                                      sldf_date_name_width_t width)
{
    return sldf_dates_month_name(locale, month_index, width);
}

const char* stdic_datetime_weekday_name(const char* locale, size_t weekday,
                                        sldf_date_name_width_t width)
{
    return sldf_dates_weekday_name(locale, weekday, width);
}

bool stdic_datetime_valid(const stdic_datetime_t* value)
{
    return sldf_dates_valid(value);
}

bool stdic_datetime_is_leap_year(int32_t year)
{
    return sldf_dates_is_leap_year(year);
}

uint8_t stdic_datetime_days_in_month(int32_t year, uint8_t month)
{
    return sldf_dates_days_in_month(year, month);
}

int stdic_datetime_weekday(int32_t year, uint8_t month, uint8_t day)
{
    return sldf_dates_weekday(year, month, day);
}

bool stdic_datetime_add_days(const stdic_datetime_t* value, int64_t days,
                             stdic_datetime_t* out)
{
    return sldf_dates_add_days(value, days, out);
}

bool stdic_datetime_add_months(const stdic_datetime_t* value, int64_t months,
                               stdic_datetime_t* out)
{
    return sldf_dates_add_months(value, months, out);
}

bool stdic_datetime_days_between(const stdic_datetime_t* a,
                                 const stdic_datetime_t* b, int64_t* out)
{
    return sldf_dates_days_between(a, b, out);
}
