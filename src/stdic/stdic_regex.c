/* SUStdIClib — regex over SRE (SUTS-002). See stdic_regex.h. */

#include "stdic/stdic_regex.h"

static stdic_status_t map_sre(suts_sre_status_t st)
{
    switch (st) {
    case SUTS_SRE_OK:                    return STDIC_OK;
    case SUTS_SRE_MATCH:                 return STDIC_OK;
    case SUTS_SRE_NOMATCH:               return STDIC_NOT_FOUND;
    case SUTS_SRE_ERR_BAD_PATTERN:       return STDIC_ERR_PARSE;
    case SUTS_SRE_ERR_BUFFER_TOO_SMALL:  return STDIC_ERR_BUFFER_TOO_SMALL;
    case SUTS_SRE_ERR_UNSUPPORTED:       return STDIC_ERR_UNSUPPORTED;
    default:                             return STDIC_ERR_INVALID_ARG;
    }
}

stdic_status_t stdic_regex_compile(const char* pattern, size_t len,
                                   uint32_t flags, stdic_regex_t* out)
{
    suts_sre_flags_t f = SUTS_SRE_FLAG_NONE;
    if (!pattern || !out) return STDIC_ERR_INVALID_ARG;
    if (flags & (uint32_t)STDIC_REGEX_IGNORE_CASE) f |= SUTS_SRE_FLAG_IGNORE_CASE;
    if (flags & (uint32_t)STDIC_REGEX_MULTILINE)   f |= SUTS_SRE_FLAG_MULTILINE;
    if (flags & (uint32_t)STDIC_REGEX_MATCH_SCP)   f |= SUTS_SRE_FLAG_MATCH_SCP;
    return map_sre(suts_sre_compile(pattern, len, f, out));
}

stdic_status_t stdic_regex_search(const stdic_regex_t* re,
                                  const sucs_ex_char_t* text, size_t len,
                                  size_t start,
                                  stdic_regex_match_t* out_match)
{
    size_t s = 0u, e = 0u;
    suts_sre_status_t st;
    if (!re || !out_match) return STDIC_ERR_INVALID_ARG;
    if (len > 0u && !text) return STDIC_ERR_INVALID_ARG;
    st = suts_sre_search(re, text, len, start, &s, &e);
    if (st == SUTS_SRE_MATCH || st == SUTS_SRE_OK) {
        out_match->start = s;
        out_match->end = e;
    }
    return map_sre(st);
}

stdic_status_t stdic_regex_match_at(const stdic_regex_t* re,
                                    const sucs_ex_char_t* text, size_t len,
                                    size_t start,
                                    stdic_regex_match_t* out_match)
{
    size_t s = 0u, e = 0u;
    suts_sre_status_t st;
    if (!re || !out_match) return STDIC_ERR_INVALID_ARG;
    if (len > 0u && !text) return STDIC_ERR_INVALID_ARG;
    st = suts_sre_match_at(re, text, len, start, &s, &e);
    if (st == SUTS_SRE_MATCH || st == SUTS_SRE_OK) {
        out_match->start = s;
        out_match->end = e;
    }
    return map_sre(st);
}

stdic_status_t stdic_regex_find_all(const stdic_regex_t* re,
                                    const sucs_ex_char_t* text, size_t len,
                                    size_t start,
                                    stdic_regex_match_t* out, size_t cap,
                                    size_t* out_count)
{
    size_t pos = start, count = 0u;
    if (!re) return STDIC_ERR_INVALID_ARG;
    if (len > 0u && !text) return STDIC_ERR_INVALID_ARG;
    if (cap > 0u && !out) return STDIC_ERR_INVALID_ARG;
    for (;;) {
        stdic_regex_match_t m;
        stdic_status_t st = stdic_regex_search(re, text, len, pos, &m);
        if (st == STDIC_NOT_FOUND) break;
        if (st != STDIC_OK) return st;
        if (count < cap) out[count] = m;
        count++;
        pos = (m.end > m.start) ? m.end : m.end + 1u;
        if (pos > len) break;
    }
    if (out_count) *out_count = count;
    return count <= cap ? STDIC_OK : STDIC_ERR_BUFFER_TOO_SMALL;
}

stdic_status_t stdic_regex_replace(const stdic_regex_t* re,
                                   const sucs_ex_char_t* text, size_t len,
                                   const sucs_ex_char_t* replacement,
                                   size_t replacement_len,
                                   sucs_ex_char_t* out, size_t cap,
                                   size_t* out_len)
{
    /* Two passes over the same deterministic scan: measure, then write.
     * Greedy leftmost-longest matches are recomputed identically. */
    size_t pos = 0u, last = 0u, total = 0u, i;
    int pass;
    if (!re) return STDIC_ERR_INVALID_ARG;
    if (len > 0u && !text) return STDIC_ERR_INVALID_ARG;
    if (replacement_len > 0u && !replacement) return STDIC_ERR_INVALID_ARG;
    if (cap > 0u && !out) return STDIC_ERR_INVALID_ARG;
    for (pass = 0; pass < 2; pass++) {
        size_t o = 0u;
        pos = 0u; last = 0u;
        for (;;) {
            stdic_regex_match_t m;
            stdic_status_t st = stdic_regex_search(re, text, len, pos, &m);
            if (st == STDIC_NOT_FOUND) break;
            if (st != STDIC_OK) return st;
            if (pass == 1) {
                for (i = last; i < m.start; i++) out[o++] = text[i];
            } else {
                o += m.start - last;
            }
            for (i = 0; i < replacement_len; ) {
                sucs_ex_char_t c = replacement[i];
                if (c == (sucs_ex_char_t)'$' && i + 1u < replacement_len &&
                    replacement[i + 1u] == (sucs_ex_char_t)'0') {
                    if (pass == 1) {
                        size_t k;
                        for (k = m.start; k < m.end; k++) out[o++] = text[k];
                    } else {
                        o += m.end - m.start;
                    }
                    i += 2u;
                } else if (c == (sucs_ex_char_t)'$' && i + 1u < replacement_len &&
                           replacement[i + 1u] == (sucs_ex_char_t)'$') {
                    if (pass == 1) out[o++] = (sucs_ex_char_t)'$';
                    else o++;
                    i += 2u;
                } else {
                    if (pass == 1) out[o++] = c;
                    else o++;
                    i++;
                }
            }
            last = m.end;
            pos = (m.end > m.start) ? m.end : m.end + 1u;
            if (pos > len) { last = len; break; }
        }
        if (pass == 1 && last < len) {
            for (i = last; i < len; i++) out[o++] = text[i];
        } else if (pass == 0) {
            o += len - last;
        }
        if (pass == 0) {
            total = o;
            if (cap < total) return STDIC_ERR_BUFFER_TOO_SMALL;
        } else {
            if (out_len) *out_len = o;
        }
    }
    (void)total;
    return STDIC_OK;
}

bool stdic_regex_test(const stdic_regex_t* re,
                      const sucs_ex_char_t* text, size_t len)
{
    stdic_regex_match_t m;
    return stdic_regex_search(re, text, len, 0u, &m) == STDIC_OK;
}
