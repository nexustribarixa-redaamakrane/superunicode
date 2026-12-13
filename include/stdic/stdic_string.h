#ifndef STDIC_STDIC_STRING_H
#define STDIC_STDIC_STRING_H

/* SUStdIClib — Unicode-aware string operations over sucs_ex_char_t
 * arrays (length-bounded; never NUL-terminated assumptions).
 *
 * All operations work in codepoints. Case operations are simple (1:1)
 * mappings (see stdic_char.h) and are therefore length-preserving.
 * Output-producing operations take a caller buffer and `cap` in
 * codepoints; on STDIC_ERR_BUFFER_TOO_SMALL the output and *out_len are
 * unchanged where `out_len` is reported.
 */

#include <stdbool.h>
#include <stddef.h>

#include "stdic/stdic_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ── Comparison ───────────────────────────────────────────────────── */
/* Codepoint-lexicographic compare: -1/0/+1. A NULL data pointer is only
 * valid with length 0. */
int stdic_string_compare(const sucs_ex_char_t* a, size_t an,
                         const sucs_ex_char_t* b, size_t bn);
bool stdic_string_equal(const sucs_ex_char_t* a, size_t an,
                        const sucs_ex_char_t* b, size_t bn);
/* Folded compare with the stdic_char_to_fold rules for `locale`
 * (NULL = default). Lengths must match under simple folding. */
int stdic_string_compare_folded(const char* locale,
                                const sucs_ex_char_t* a, size_t an,
                                const sucs_ex_char_t* b, size_t bn);

/* ── Searching ────────────────────────────────────────────────────── */
/* First index of `needle` in `haystack` at or after `start`, or
 * STDIC_NOT_FOUND. An empty needle matches at `start` (when start<=hn).
 * NULL data with nonzero length is STDIC_ERR_INVALID_ARG. */
stdic_status_t stdic_string_find(const sucs_ex_char_t* haystack, size_t hn,
                                 const sucs_ex_char_t* needle, size_t nn,
                                 size_t start, size_t* out_index);
bool stdic_string_contains(const sucs_ex_char_t* haystack, size_t hn,
                           const sucs_ex_char_t* needle, size_t nn);
bool stdic_string_starts_with(const sucs_ex_char_t* s, size_t sn,
                              const sucs_ex_char_t* prefix, size_t pn);
bool stdic_string_ends_with(const sucs_ex_char_t* s, size_t sn,
                            const sucs_ex_char_t* suffix, size_t pn);

/* Case-insensitive find using simple folding; same contract as find. */
stdic_status_t stdic_string_find_folded(const char* locale,
                                        const sucs_ex_char_t* haystack,
                                        size_t hn,
                                        const sucs_ex_char_t* needle,
                                        size_t nn, size_t start,
                                        size_t* out_index);

/* ── Case transforms (length-preserving, simple mapping) ──────────── */
/* out must hold `cap >= n` codepoints; out_len (when non-NULL) receives
 * n. in/out must not alias (use the in-place forms for that). Lowercase
 * applies the Greek final-sigma rule: U+03A3 preceded by a letter/mark
 * and not followed by a letter/mark becomes U+03C2, else U+03C3. */
stdic_status_t stdic_string_to_upper(const char* locale,
                                     const sucs_ex_char_t* in, size_t n,
                                     sucs_ex_char_t* out, size_t cap,
                                     size_t* out_len);
stdic_status_t stdic_string_to_lower(const char* locale,
                                     const sucs_ex_char_t* in, size_t n,
                                     sucs_ex_char_t* out, size_t cap,
                                     size_t* out_len);
stdic_status_t stdic_string_to_fold(const char* locale,
                                    const sucs_ex_char_t* in, size_t n,
                                    sucs_ex_char_t* out, size_t cap,
                                    size_t* out_len);
stdic_status_t stdic_string_upper_in_place(const char* locale,
                                           sucs_ex_char_t* s, size_t n);
stdic_status_t stdic_string_lower_in_place(const char* locale,
                                           sucs_ex_char_t* s, size_t n);
stdic_status_t stdic_string_fold_in_place(const char* locale,
                                          sucs_ex_char_t* s, size_t n);

/* ── Trimming / reversal ──────────────────────────────────────────── */
/* Trim leading/trailing whitespace codepoints (stdic_char_is_whitespace)
 * into out. Returns BUFFER_TOO_SMALL (output unchanged) when cap < the
 * trimmed length. */
stdic_status_t stdic_string_trim(const sucs_ex_char_t* in, size_t n,
                                 sucs_ex_char_t* out, size_t cap,
                                 size_t* out_len);
/* Reverse codepoints into out (out may alias in). WARNING: this reverses
 * codepoints, not grapheme clusters; combining sequences are split.
 * Use stdic_break grapheme segments if cluster integrity matters. */
stdic_status_t stdic_string_reverse(const sucs_ex_char_t* in, size_t n,
                                    sucs_ex_char_t* out, size_t cap,
                                    size_t* out_len);

/* Count codepoints satisfying a stdic_char predicate by kind. */
size_t stdic_string_count_letters(const sucs_ex_char_t* s, size_t n);
size_t stdic_string_count_digits(const sucs_ex_char_t* s, size_t n);

#ifdef __cplusplus
}
#endif

#endif /* STDIC_STDIC_STRING_H */
