/* SUStdIClib — Unicode-aware string operations. See stdic_string.h. */

#include "stdic/stdic_string.h"
#include "stdic/stdic_char.h"
#include "stdic_internal.h"

static bool ptr_ok(const sucs_ex_char_t* p, size_t n)
{
    return n == 0u || p != NULL;
}

int stdic_string_compare(const sucs_ex_char_t* a, size_t an,
                         const sucs_ex_char_t* b, size_t bn)
{
    size_t i, m = an < bn ? an : bn;
    for (i = 0; i < m; i++) {
        if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
    }
    if (an == bn) return 0;
    return an < bn ? -1 : 1;
}

bool stdic_string_equal(const sucs_ex_char_t* a, size_t an,
                        const sucs_ex_char_t* b, size_t bn)
{
    return stdic_string_compare(a, an, b, bn) == 0;
}

int stdic_string_compare_folded(const char* locale,
                                const sucs_ex_char_t* a, size_t an,
                                const sucs_ex_char_t* b, size_t bn)
{
    size_t i, m = an < bn ? an : bn;
    for (i = 0; i < m; i++) {
        sucs_ex_char_t fa = stdic_char_to_fold(a[i], locale);
        sucs_ex_char_t fb = stdic_char_to_fold(b[i], locale);
        if (fa != fb) return fa < fb ? -1 : 1;
    }
    if (an == bn) return 0;
    return an < bn ? -1 : 1;
}

/* ── Searching ────────────────────────────────────────────────────── */

static stdic_status_t find_impl(const char* locale, bool folded,
                                const sucs_ex_char_t* h, size_t hn,
                                const sucs_ex_char_t* nd, size_t nn,
                                size_t start, size_t* out_index)
{
    size_t i, j;
    if (!out_index) return STDIC_ERR_INVALID_ARG;
    if (!ptr_ok(h, hn) || !ptr_ok(nd, nn)) return STDIC_ERR_INVALID_ARG;
    if (start > hn) return STDIC_NOT_FOUND;
    if (nn == 0u) { *out_index = start; return STDIC_OK; }
    if (nn > hn) return STDIC_NOT_FOUND;
    for (i = start; i + nn <= hn; i++) {
        bool match = true;
        for (j = 0; j < nn; j++) {
            sucs_ex_char_t a = h[i + j], b = nd[j];
            if (folded) {
                a = stdic_char_to_fold(a, locale);
                b = stdic_char_to_fold(b, locale);
            }
            if (a != b) { match = false; break; }
        }
        if (match) { *out_index = i; return STDIC_OK; }
    }
    return STDIC_NOT_FOUND;
}

stdic_status_t stdic_string_find(const sucs_ex_char_t* haystack, size_t hn,
                                 const sucs_ex_char_t* needle, size_t nn,
                                 size_t start, size_t* out_index)
{
    return find_impl(NULL, false, haystack, hn, needle, nn, start, out_index);
}

stdic_status_t stdic_string_find_folded(const char* locale,
                                        const sucs_ex_char_t* haystack,
                                        size_t hn,
                                        const sucs_ex_char_t* needle,
                                        size_t nn, size_t start,
                                        size_t* out_index)
{
    return find_impl(locale, true, haystack, hn, needle, nn, start, out_index);
}

bool stdic_string_contains(const sucs_ex_char_t* haystack, size_t hn,
                           const sucs_ex_char_t* needle, size_t nn)
{
    size_t idx;
    return stdic_string_find(haystack, hn, needle, nn, 0u, &idx) == STDIC_OK;
}

bool stdic_string_starts_with(const sucs_ex_char_t* s, size_t sn,
                              const sucs_ex_char_t* prefix, size_t pn)
{
    size_t i;
    if (!ptr_ok(s, sn) || !ptr_ok(prefix, pn) || pn > sn) return false;
    for (i = 0; i < pn; i++) if (s[i] != prefix[i]) return false;
    return true;
}

bool stdic_string_ends_with(const sucs_ex_char_t* s, size_t sn,
                            const sucs_ex_char_t* suffix, size_t pn)
{
    size_t i;
    if (!ptr_ok(s, sn) || !ptr_ok(suffix, pn) || pn > sn) return false;
    for (i = 0; i < pn; i++) if (s[sn - pn + i] != suffix[i]) return false;
    return true;
}

/* ── Case transforms ──────────────────────────────────────────────── */

enum case_op { OP_UPPER, OP_LOWER, OP_FOLD };

static sucs_ex_char_t map_one(enum case_op op, const char* locale,
                              sucs_ex_char_t cp)
{
    if (op == OP_UPPER) return stdic_char_to_upper(cp, locale);
    if (op == OP_LOWER) return stdic_char_to_lower(cp, locale);
    return stdic_char_to_fold(cp, locale);
}

/* Greek final sigma (lowercase operation only, non-Turkic):
 * U+03A3 -> U+03C2 when preceded by a letter/mark (skipping marks is
 * not attempted) and not followed by a letter/mark; else U+03C3. */
static sucs_ex_char_t lower_with_context(const char* locale,
                                         const sucs_ex_char_t* in, size_t n,
                                         size_t i)
{
    sucs_ex_char_t cp = in[i];
    bool prev_letter, next_letter;
    if (cp != 0x03A3ULL || stdic__locale_is_turkic(locale))
        return stdic_char_to_lower(cp, locale);
    prev_letter = i > 0u &&
        (stdic_char_is_letter(in[i - 1]) || stdic_char_is_mark(in[i - 1]));
    next_letter = i + 1u < n &&
        (stdic_char_is_letter(in[i + 1]) || stdic_char_is_mark(in[i + 1]));
    return (prev_letter && !next_letter) ? 0x03C2ULL : 0x03C3ULL;
}

static stdic_status_t transform_copy(enum case_op op, const char* locale,
                                     const sucs_ex_char_t* in, size_t n,
                                     sucs_ex_char_t* out, size_t cap,
                                     size_t* out_len)
{
    size_t i;
    if (!ptr_ok(in, n) || !ptr_ok(out, n)) return STDIC_ERR_INVALID_ARG;
    if (cap < n) return STDIC_ERR_BUFFER_TOO_SMALL;
    if (in == out) return STDIC_ERR_INVALID_ARG; /* use in-place form */
    for (i = 0; i < n; i++) {
        out[i] = (op == OP_LOWER) ? lower_with_context(locale, in, n, i)
                                  : map_one(op, locale, in[i]);
    }
    if (out_len) *out_len = n;
    return STDIC_OK;
}

static stdic_status_t transform_in_place(enum case_op op, const char* locale,
                                         sucs_ex_char_t* s, size_t n)
{
    size_t i;
    if (!ptr_ok(s, n)) return STDIC_ERR_INVALID_ARG;
    if (op == OP_LOWER) {
        /* Context reads neighbours; lowering letter->letter keeps the
         * letter/mark neighbour tests stable for ASCII/Greek inputs in
         * the mapped ranges, so a single left-to-right pass is sound
         * for the sigma lookahead (it reads in[i+1], not yet lowered,
         * which is still a letter iff its lowercase is). */
        for (i = 0; i < n; i++) s[i] = lower_with_context(locale, s, n, i);
        return STDIC_OK;
    }
    for (i = 0; i < n; i++) s[i] = map_one(op, locale, s[i]);
    return STDIC_OK;
}

stdic_status_t stdic_string_to_upper(const char* locale,
                                     const sucs_ex_char_t* in, size_t n,
                                     sucs_ex_char_t* out, size_t cap,
                                     size_t* out_len)
{
    return transform_copy(OP_UPPER, locale, in, n, out, cap, out_len);
}

stdic_status_t stdic_string_to_lower(const char* locale,
                                     const sucs_ex_char_t* in, size_t n,
                                     sucs_ex_char_t* out, size_t cap,
                                     size_t* out_len)
{
    return transform_copy(OP_LOWER, locale, in, n, out, cap, out_len);
}

stdic_status_t stdic_string_to_fold(const char* locale,
                                    const sucs_ex_char_t* in, size_t n,
                                    sucs_ex_char_t* out, size_t cap,
                                    size_t* out_len)
{
    return transform_copy(OP_FOLD, locale, in, n, out, cap, out_len);
}

stdic_status_t stdic_string_upper_in_place(const char* locale,
                                           sucs_ex_char_t* s, size_t n)
{
    return transform_in_place(OP_UPPER, locale, s, n);
}

stdic_status_t stdic_string_lower_in_place(const char* locale,
                                           sucs_ex_char_t* s, size_t n)
{
    return transform_in_place(OP_LOWER, locale, s, n);
}

stdic_status_t stdic_string_fold_in_place(const char* locale,
                                          sucs_ex_char_t* s, size_t n)
{
    return transform_in_place(OP_FOLD, locale, s, n);
}

/* ── Trim / reverse / count ───────────────────────────────────────── */

stdic_status_t stdic_string_trim(const sucs_ex_char_t* in, size_t n,
                                 sucs_ex_char_t* out, size_t cap,
                                 size_t* out_len)
{
    size_t lo = 0u, hi = n, i, m;
    if (!ptr_ok(in, n)) return STDIC_ERR_INVALID_ARG;
    while (lo < n && stdic_char_is_whitespace(in[lo])) lo++;
    while (hi > lo && stdic_char_is_whitespace(in[hi - 1u])) hi--;
    m = hi - lo;
    if (!ptr_ok(out, m) || cap < m) return STDIC_ERR_BUFFER_TOO_SMALL;
    for (i = 0; i < m; i++) out[i] = in[lo + i];
    if (out_len) *out_len = m;
    return STDIC_OK;
}

stdic_status_t stdic_string_reverse(const sucs_ex_char_t* in, size_t n,
                                    sucs_ex_char_t* out, size_t cap,
                                    size_t* out_len)
{
    size_t i;
    if (!ptr_ok(in, n) || !ptr_ok(out, n)) return STDIC_ERR_INVALID_ARG;
    if (cap < n) return STDIC_ERR_BUFFER_TOO_SMALL;
    if (in == out) {
        for (i = 0; i < n / 2u; i++) {
            sucs_ex_char_t t = out[i];
            out[i] = out[n - 1u - i];
            out[n - 1u - i] = t;
        }
    } else {
        for (i = 0; i < n; i++) out[i] = in[n - 1u - i];
    }
    if (out_len) *out_len = n;
    return STDIC_OK;
}

size_t stdic_string_count_letters(const sucs_ex_char_t* s, size_t n)
{
    size_t i, c = 0u;
    if (!s) return 0u;
    for (i = 0; i < n; i++) if (stdic_char_is_letter(s[i])) c++;
    return c;
}

size_t stdic_string_count_digits(const sucs_ex_char_t* s, size_t n)
{
    size_t i, c = 0u;
    if (!s) return 0u;
    for (i = 0; i < n; i++) if (stdic_char_is_digit(s[i])) c++;
    return c;
}
