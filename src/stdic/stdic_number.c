/* SUStdIClib — number formatting (delegates to SLDF Numbers) and
 * parsing (implemented here; SLDF has no parser). See stdic_number.h. */

#include "stdic/stdic_number.h"
#include "stdic/stdic_char.h"
#include "stdic_internal.h"

#include "suts/suts_sldf_numbers.h"
#include "suts/suts_sldf_supplemental.h"
#include "suts/suts_sldf_core.h"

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

#define FWD(expr) map_sldf((expr))

stdic_status_t stdic_number_format_decimal(
    const char* locale, const char* number_system, const char* value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    return FWD(sldf_numbers_format_decimal(locale, number_system, value,
                                           out, cap, out_len));
}

stdic_status_t stdic_number_format_decimal_mode(
    const char* locale, const char* number_system, const char* value,
    stdic_number_rounding_t mode,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    if (mode < STDIC_NUMBER_ROUND_HALF_EVEN || mode > STDIC_NUMBER_ROUND_UP)
        return STDIC_ERR_INVALID_ARG;
    return FWD(sldf_numbers_format_decimal_mode(
        locale, number_system, value, (sldf_number_rounding_mode_t)mode,
        out, cap, out_len));
}

stdic_status_t stdic_number_format_integer(
    const char* locale, const char* number_system, long long value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    return FWD(sldf_numbers_format_integer(locale, number_system, value,
                                           out, cap, out_len));
}

stdic_status_t stdic_number_format_percent(
    const char* locale, const char* number_system, const char* value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    return FWD(sldf_numbers_format_percent(locale, number_system, value,
                                           out, cap, out_len));
}

stdic_status_t stdic_number_format_currency(
    const char* locale, const char* number_system, const char* value,
    const char* currency_code,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    return FWD(sldf_numbers_format_currency(locale, number_system, value,
                                            currency_code, out, cap, out_len));
}

stdic_status_t stdic_number_format_currency_accounting(
    const char* locale, const char* number_system, const char* value,
    const char* currency_code,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    return FWD(sldf_numbers_format_currency_accounting(
        locale, number_system, value, currency_code, out, cap, out_len));
}

stdic_status_t stdic_number_format_scientific(
    const char* locale, const char* number_system, const char* value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    return FWD(sldf_numbers_format_scientific(locale, number_system, value,
                                              out, cap, out_len));
}

stdic_status_t stdic_number_format_infinity(
    const char* locale, const char* number_system, int negative,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    return FWD(sldf_numbers_format_infinity_signed(locale, number_system,
                                                   negative, out, cap, out_len));
}

stdic_status_t stdic_number_format_nan(
    const char* locale, const char* number_system,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    return FWD(sldf_numbers_format_nan(locale, number_system,
                                       out, cap, out_len));
}

stdic_plural_category_t stdic_number_plural(const char* locale,
                                            const char* value)
{
    return (stdic_plural_category_t)sldf_numbers_plural(locale, value);
}

bool stdic_number_currency_fraction_digits(const char* code, unsigned* out)
{
    const sldf_currency_fraction_t* f;
    if (!code || !out) return false;
    f = sldf_supplemental_currency_fraction_for_code(code);
    if (!f) return false;
    *out = f->digits;
    return true;
}

/* ── Parsing ──────────────────────────────────────────────────────── */

enum parse_mode { PM_DECIMAL, PM_PERCENT, PM_CURRENCY, PM_ACCOUNTING };

static void trim_ws(const sucs_ex_char_t* t, size_t* lo, size_t* hi)
{
    while (*lo < *hi && stdic_char_is_whitespace(t[*lo])) (*lo)++;
    while (*hi > *lo && stdic_char_is_whitespace(t[*hi - 1u])) (*hi)--;
}

static bool range_eq(const sucs_ex_char_t* t, size_t lo, size_t n,
                     const sucs_ex_char_t* sym, size_t sn)
{
    size_t i;
    if (n < sn) return false;
    for (i = 0; i < sn; i++) if (t[lo + i] != sym[i]) return false;
    return true;
}

/* Exact decimal /100 on a canonical ASCII string in place.
 * s: [-]digits[.digits], NUL-terminated; *io_len excludes the NUL.
 * The caller guarantees at least 4 spare bytes after the NUL slot
 * (parse_impl reserves them). Pure digit shifting, in place: remove
 * the point, then reinsert it two places further left, prefixing
 * "0.00..." when the result needs a leading zero integer part. */
static void divide_by_100(char* s, size_t* io_len)
{
    size_t len = *io_len, i, digits = 0u, frac = 0u, shift, start;
    bool neg = (len > 0u && s[0] == '-');
    start = neg ? 1u : 0u;
    for (i = start; i < len; i++) {
        if (s[i] == '.') continue;
        digits++;
    }
    if (len > start && s[len - 1u] != '.') {
        for (i = len; i > start && s[i - 1u] != '.'; i--) frac++;
        if (i == start) frac = 0u; /* no point found */
    }
    shift = frac + 2u; /* digits after the point in the result */
    /* Remove the existing point if present. */
    for (i = start; i < len; i++) {
        if (s[i] == '.') {
            size_t j;
            for (j = i; j + 1u < len; j++) s[j] = s[j + 1u];
            len--;
            break;
        }
    }
    if (shift < digits) {
        /* Insert '.' at start + (digits - shift): open a gap. */
        size_t at = start + (digits - shift), j;
        for (j = len; j > at; j--) s[j] = s[j - 1u];
        s[at] = '.';
        len++;
    } else {
        /* Prefix "0." + (shift - digits) zeros before the digits. */
        size_t zeros = shift - digits, grow = 2u + zeros, j;
        for (j = len; j > start; j--) s[j + grow - 1u] = s[j - 1u];
        s[start] = '0';
        s[start + 1u] = '.';
        for (j = 0; j < zeros; j++) s[start + 2u + j] = '0';
        len += grow;
    }
    s[len] = '\0';
    *io_len = len;
}

static stdic_status_t parse_impl(const char* locale, const char* system,
                                 const sucs_ex_char_t* text, size_t len,
                                 enum parse_mode mode,
                                 char* out, size_t cap, size_t* out_len)
{
    sucs_ex_char_t digits[SUTS_SLDF_NUMBERS_DIGIT_COUNT];
    sucs_ex_char_t dec, grp, minus, plus, pct;
    size_t lo = 0u, hi = len, i, dec_pos = (size_t)-1;
    size_t int_digits = 0u, frac_digits = 0u, need;
    bool negative = false, seen_digit = false, prev_group = false;
    const sldf_locale_t* fmt = NULL;
    const sucs_ex_char_t* sym = NULL;
    size_t sym_len = 0u;

    if (!locale || !out || cap == 0u) return STDIC_ERR_INVALID_ARG;
    if (len > 0u && !text) return STDIC_ERR_INVALID_ARG;
    if (!sldf_numbers_digits(locale, system, digits))
        return STDIC_NOT_FOUND;
    dec = sldf_numbers_decimal_separator(locale, system);
    grp = sldf_numbers_group_separator(locale, system);
    minus = sldf_numbers_minus_sign(locale, system);
    plus = sldf_numbers_plus_sign(locale, system);
    pct = sldf_numbers_percent_sign(locale, system);
    if (minus == 0u) minus = (sucs_ex_char_t)'-';
    if (plus == 0u) plus = (sucs_ex_char_t)'+';

    trim_ws(text, &lo, &hi);

    if (mode == PM_ACCOUNTING && hi > lo &&
        text[lo] == (sucs_ex_char_t)'(' && text[hi - 1u] == (sucs_ex_char_t)')') {
        negative = true;
        lo++; hi--;
        trim_ws(text, &lo, &hi);
    }

    if (mode == PM_PERCENT && pct != 0u && hi > lo && text[hi - 1u] == pct) {
        hi--;
        trim_ws(text, &lo, &hi);
    }

    if (mode == PM_CURRENCY || mode == PM_ACCOUNTING) {
        fmt = sldf_locale_resolve_formatting(locale);
        if (fmt) {
            sym = fmt->numeric.currency_symbol;
            sym_len = fmt->numeric.currency_symbol_length;
        }
        if (sym && sym_len > 0u) {
            if (range_eq(text, lo, hi - lo, sym, sym_len)) {
                lo += sym_len;
            } else if (hi - lo >= sym_len &&
                       range_eq(text, hi - sym_len, sym_len, sym, sym_len)) {
                hi -= sym_len;
            }
            trim_ws(text, &lo, &hi);
        }
    }

    /* Sign (one, at either end; accounting already set negative). */
    if (hi > lo && text[lo] == minus) { negative = true; lo++; }
    else if (hi > lo && text[lo] == plus) { lo++; }
    else if (hi > lo && text[hi - 1u] == minus && mode == PM_DECIMAL) {
        negative = true; hi--;
    }
    trim_ws(text, &lo, &hi);
    if (hi <= lo) return STDIC_ERR_PARSE;

    /* Pass 1: validate and count. Group separators are legal only in
     * the integer part, never leading/trailing/consecutive/decast. */
    for (i = lo; i < hi; i++) {
        sucs_ex_char_t c = text[i];
        if (dec != 0u && c == dec) {
            if (dec_pos != (size_t)-1) return STDIC_ERR_PARSE;
            if (prev_group) return STDIC_ERR_PARSE;
            dec_pos = i;
            prev_group = false;
            continue;
        }
        if (grp != 0u && c == grp) {
            if (dec_pos != (size_t)-1) return STDIC_ERR_PARSE;
            if (!seen_digit || prev_group) return STDIC_ERR_PARSE;
            if (i + 1u >= hi) return STDIC_ERR_PARSE;
            prev_group = true;
            continue;
        }
        if (stdic_char_digit_value_in_system(c, digits) < 0)
            return STDIC_ERR_PARSE;
        seen_digit = true;
        prev_group = false;
        if (dec_pos == (size_t)-1) int_digits++; else frac_digits++;
    }
    if (!seen_digit) return STDIC_ERR_PARSE;
    if (dec_pos != (size_t)-1 && int_digits == 0u && frac_digits == 0u)
        return STDIC_ERR_PARSE;
    if (prev_group) return STDIC_ERR_PARSE;

    need = (negative ? 1u : 0u) + int_digits +
           (frac_digits > 0u ? 1u + frac_digits : 0u);
    if (mode == PM_PERCENT) need += 4u; /* rebuild may add "0.00" */
    if (cap <= need) return STDIC_ERR_BUFFER_TOO_SMALL;

    /* Pass 2: write canonical ASCII. */
    {
        size_t o = 0u;
        if (negative) out[o++] = '-';
        for (i = lo; i < hi; i++) {
            int v;
            if (dec != 0u && text[i] == dec) { out[o++] = '.'; continue; }
            if (grp != 0u && text[i] == grp) continue;
            v = stdic_char_digit_value_in_system(text[i], digits);
            out[o++] = (char)('0' + v);
        }
        out[o] = '\0';
        if (mode == PM_PERCENT) divide_by_100(out, &o);
        if (out_len) *out_len = o;
    }
    return STDIC_OK;
}

stdic_status_t stdic_number_parse_decimal(
    const char* locale, const char* number_system,
    const sucs_ex_char_t* text, size_t len,
    char* out, size_t cap, size_t* out_len)
{
    return parse_impl(locale, number_system, text, len, PM_DECIMAL,
                      out, cap, out_len);
}

stdic_status_t stdic_number_parse_percent(
    const char* locale, const char* number_system,
    const sucs_ex_char_t* text, size_t len,
    char* out, size_t cap, size_t* out_len)
{
    return parse_impl(locale, number_system, text, len, PM_PERCENT,
                      out, cap, out_len);
}

stdic_status_t stdic_number_parse_currency(
    const char* locale, const char* number_system,
    const sucs_ex_char_t* text, size_t len,
    char* out, size_t cap, size_t* out_len)
{
    return parse_impl(locale, number_system, text, len, PM_CURRENCY,
                      out, cap, out_len);
}

stdic_status_t stdic_number_parse_currency_accounting(
    const char* locale, const char* number_system,
    const sucs_ex_char_t* text, size_t len,
    char* out, size_t cap, size_t* out_len)
{
    return parse_impl(locale, number_system, text, len, PM_ACCOUNTING,
                      out, cap, out_len);
}
