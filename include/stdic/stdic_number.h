#ifndef STDIC_STDIC_NUMBER_H
#define STDIC_STDIC_NUMBER_H

/* SUStdIClib — localized number formatting and parsing over SLDF
 * Numbers (SUTS-003 Phase 3) and Supplemental (Phase 6).
 *
 * Formatting input is the canonical ASCII decimal literal SLDF itself
 * takes (optional sign, digits, optional '.', no exponent): SUStdIClib
 * deliberately does not invent a binary-floating-point conversion in
 * 0.1.0, because exact decimal rendering of doubles needs a stated
 * rounding contract that SLDF's patterns already provide for decimal
 * input. `long long` integers format through SLDF's integer API.
 * Output is a NUL-terminated sucs_ex_char_t array; cap includes the
 * terminator; *out_len excludes it; outputs are unchanged on error.
 *
 * Parsing is the inverse direction SLDF does not provide: localized
 * codepoint text -> canonical ASCII decimal string ("-1234.5"), using
 * the locale's SLDF numbering-system digits and separators strictly
 * (foreign digits are a parse error). `number_system` NULL/"" selects
 * the locale's inherited default system. Percent parsing divides by
 * 100 exactly (decimal shift, no floating point). Currency parsing
 * strips the locale's currency symbol codepoints (from the SLDF
 * formatting block) at either end; accounting parsing additionally
 * treats a parenthesized amount as negative.
 */

#include <stdbool.h>
#include <stddef.h>

#include "stdic/stdic_types.h"
#include "suts/suts_sldf.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    STDIC_NUMBER_ROUND_HALF_EVEN = 0, /* SLDF default */
    STDIC_NUMBER_ROUND_HALF_UP,
    STDIC_NUMBER_ROUND_HALF_DOWN,
    STDIC_NUMBER_ROUND_DOWN, /* toward zero */
    STDIC_NUMBER_ROUND_UP    /* away from zero */
} stdic_number_rounding_t;

typedef enum {
    STDIC_PLURAL_ZERO = 0,
    STDIC_PLURAL_ONE,
    STDIC_PLURAL_TWO,
    STDIC_PLURAL_FEW,
    STDIC_PLURAL_MANY,
    STDIC_PLURAL_OTHER
} stdic_plural_category_t;

/* ── Formatting (canonical decimal literal in) ────────────────────── */
stdic_status_t stdic_number_format_decimal(
    const char* locale, const char* number_system, const char* value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);
stdic_status_t stdic_number_format_decimal_mode(
    const char* locale, const char* number_system, const char* value,
    stdic_number_rounding_t mode,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);
stdic_status_t stdic_number_format_integer(
    const char* locale, const char* number_system, long long value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);
stdic_status_t stdic_number_format_percent(
    const char* locale, const char* number_system, const char* value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);
stdic_status_t stdic_number_format_currency(
    const char* locale, const char* number_system, const char* value,
    const char* currency_code,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);
stdic_status_t stdic_number_format_currency_accounting(
    const char* locale, const char* number_system, const char* value,
    const char* currency_code,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);
stdic_status_t stdic_number_format_scientific(
    const char* locale, const char* number_system, const char* value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);
stdic_status_t stdic_number_format_infinity(
    const char* locale, const char* number_system, int negative,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);
stdic_status_t stdic_number_format_nan(
    const char* locale, const char* number_system,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);

/* Cardinal plural category for a canonical integer literal, SLDF rules. */
stdic_plural_category_t stdic_number_plural(const char* locale,
                                            const char* value);

/* Fraction digits for an ISO currency code (SLDF Supplemental;
 * DEFAULT record fallback). False when code is NULL/unknown. */
bool stdic_number_currency_fraction_digits(const char* code, unsigned* out);

/* ── Parsing (localized text in, canonical decimal string out) ────── */
/* out is a NUL-terminated ASCII buffer; cap includes the NUL; *out_len
 * excludes it. Malformed input is STDIC_ERR_PARSE; unknown locale or
 * numbering-system data is STDIC_NOT_FOUND; short buffer is
 * STDIC_ERR_BUFFER_TOO_SMALL. Outputs unchanged on error. */
stdic_status_t stdic_number_parse_decimal(
    const char* locale, const char* number_system,
    const sucs_ex_char_t* text, size_t len,
    char* out, size_t cap, size_t* out_len);
stdic_status_t stdic_number_parse_percent(
    const char* locale, const char* number_system,
    const sucs_ex_char_t* text, size_t len,
    char* out, size_t cap, size_t* out_len);
stdic_status_t stdic_number_parse_currency(
    const char* locale, const char* number_system,
    const sucs_ex_char_t* text, size_t len,
    char* out, size_t cap, size_t* out_len);
stdic_status_t stdic_number_parse_currency_accounting(
    const char* locale, const char* number_system,
    const sucs_ex_char_t* text, size_t len,
    char* out, size_t cap, size_t* out_len);

#ifdef __cplusplus
}
#endif

#endif /* STDIC_STDIC_NUMBER_H */
