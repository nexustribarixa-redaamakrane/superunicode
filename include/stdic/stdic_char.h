#ifndef STDIC_STDIC_CHAR_H
#define STDIC_STDIC_CHAR_H

/* SUStdIClib — character classification and simple case mapping.
 *
 * Classification delegates to the SUTS-002 SRE property tables
 * (`suts_sre_prop_match`): curated range tables, not a full UCD. In
 * particular the letter/number ranges are block ranges, so an unassigned
 * codepoint inside a listed block may classify as a letter. That is the
 * ecosystem's existing behaviour and is stated here rather than hidden.
 *
 * Case mapping is SIMPLE (1:1) mapping only: a codepoint maps to at most
 * one codepoint, and codepoints whose full mapping is multi-codepoint
 * (e.g. U+00DF LATIN SMALL LETTER SHARP S -> "SS", U+0130 in the default
 * locale -> "i" + U+0307) are returned unchanged. Mapped ranges in 0.1.0:
 * ASCII, Latin-1 Supplement, Latin Extended-A pairs, Greek (incl. the
 * tonos pairs), Cyrillic (basic + 0400 block), and Armenian. Everything
 * else passes through unchanged. The locale argument selects tailoring
 * only: NULL/"root"/any language uses the default mapping; "tr"/"az"
 * use the Turkic i/I rules. Other locale-specific case rules (e.g.
 * Lithuanian) are not implemented in 0.1.0 and silently use the default.
 */

#include <stdbool.h>
#include <stddef.h>

#include "stdic/stdic_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ── Classification (SRE property tables) ─────────────────────────── */
bool stdic_char_is_letter(sucs_ex_char_t cp);     /* \p{L} ranges        */
bool stdic_char_is_number(sucs_ex_char_t cp);     /* \p{N} ranges        */
bool stdic_char_is_mark(sucs_ex_char_t cp);       /* \p{M} ranges        */
bool stdic_char_is_whitespace(sucs_ex_char_t cp); /* Unicode whitespace  */
bool stdic_char_is_uppercase(sucs_ex_char_t cp);
bool stdic_char_is_lowercase(sucs_ex_char_t cp);
bool stdic_char_is_titlecase(sucs_ex_char_t cp);  /* Lt digraphs         */
bool stdic_char_is_alphabetic(sucs_ex_char_t cp); /* letter or mark      */
bool stdic_char_is_alphanumeric(sucs_ex_char_t cp);
bool stdic_char_is_ascii(sucs_ex_char_t cp);      /* cp <= 0x7F          */
bool stdic_char_is_assigned(sucs_ex_char_t cp);   /* not surrogate/trap  */
bool stdic_char_is_control(sucs_ex_char_t cp);    /* Cc: 00-1F, 7F-9F    */
bool stdic_char_is_printable(sucs_ex_char_t cp);  /* not control/format* */

/* Decimal digit test and value. Covers the digit blocks of the SRE
 * number ranges: ASCII, Arabic-Indic (0660), Extended Arabic-Indic
 * (06F0), Devanagari (0966), Fullwidth (FF10). Other numbering systems
 * are handled by locale number parsing (SLDF digit tables), not here.
 * `stdic_char_digit_value` returns false and leaves *out unchanged when
 * cp is not a decimal digit in one of those blocks (or out is NULL). */
bool stdic_char_is_digit(sucs_ex_char_t cp);
bool stdic_char_digit_value(sucs_ex_char_t cp, unsigned* out);

/* Numeric value of a single digit codepoint in a numbering system given
 * as ten digit codepoints (digit 0 first, SLDF form). Returns -1 when
 * cp is not one of the ten. */
int stdic_char_digit_value_in_system(sucs_ex_char_t cp,
                                     const sucs_ex_char_t digits[10]);

/* ── Simple case mapping (1:1) ────────────────────────────────────── */
/* `locale` may be NULL (default/root mapping). See the file header for
 * the mapped ranges and the Turkic tailoring rule. */
sucs_ex_char_t stdic_char_to_upper(sucs_ex_char_t cp, const char* locale);
sucs_ex_char_t stdic_char_to_lower(sucs_ex_char_t cp, const char* locale);
/* Case folding (simple fold): lowercase mapping, plus U+03C2 -> U+03C3.
 * With a Turkic locale, I folds to U+0131 and U+0130 folds to U+0069. */
sucs_ex_char_t stdic_char_to_fold(sucs_ex_char_t cp, const char* locale);

bool stdic_char_equal_folded(sucs_ex_char_t a, sucs_ex_char_t b,
                             const char* locale);

/* ── Full case mapping (may be multi-codepoint) ─────────────────────── */
/* Full case folding per the Unicode SpecialCasing data. Returns the number
 * of codepoints written to `out` (cap in codepoints). For simple 1:1
 * mappings returns 1; for multi-codepoint mappings (e.g. U+00DF ß ->
 * U+0053 U+0053 SS) returns 2 or more. Returns 0 when `out` is NULL or
 * `cap` is 0 (measurement mode: returns the required count without
 * writing). `locale` selects tailoring: NULL/"root" uses the default
 * mapping; "tr"/"az" use Turkic i/I rules. */
size_t stdic_char_to_upper_full(sucs_ex_char_t cp, const char* locale,
                                sucs_ex_char_t* out, size_t cap);
size_t stdic_char_to_lower_full(sucs_ex_char_t cp, const char* locale,
                                sucs_ex_char_t* out, size_t cap);
size_t stdic_char_to_fold_full(sucs_ex_char_t cp, const char* locale,
                               sucs_ex_char_t* out, size_t cap);

/* ── Character properties via SUCD ────────────────────────────────── */
/* Combining Canonical Class (0..254; 0 = starter), from SUCF. */
int stdic_char_ccc(sucs_ex_char_t cp);
/* Script identifier hint from SSP (opaque 16-bit value; see SUAS-005). */
uint16_t stdic_char_script(sucs_ex_char_t cp);

#ifdef __cplusplus
}
#endif

#endif /* STDIC_STDIC_CHAR_H */
