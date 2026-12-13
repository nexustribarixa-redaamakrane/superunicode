/* SUStdIClib — SUTF-8 / vSUTF encoding via the ExtSUCS vSUTF engine.
 * SuperUnicode transformation formats only; no other byte-string encoding is offered here.
 * The vSUTF Base regime is byte-for-byte SUTF-8, so one engine serves
 * both formats; SUTF-8 additionally rejects codepoints the Base SUCS
 * space cannot hold (> 0x7FFFFFFF) and the trap range. */

#include "stdic/stdic_encoding.h"

#include "vsutf.h"

#define BASE_MAX 0x7FFFFFFFULL

static bool encodable(sucs_ex_char_t cp, int vsutf)
{
    if (!vsutf && cp > BASE_MAX) return false;
    return vsutf_codepoint_length(cp) != 0u;
}

size_t stdic_encoding_length(sucs_ex_char_t cp, int vsutf)
{
    return encodable(cp, vsutf) ? vsutf_codepoint_length(cp) : 0u;
}

stdic_status_t stdic_encoding_encode_cp(sucs_ex_char_t cp, int vsutf,
                                        uint8_t* out, size_t cap,
                                        size_t* written)
{
    size_t need, got;
    if (!out) return STDIC_ERR_INVALID_ARG;
    need = stdic_encoding_length(cp, vsutf);
    if (need == 0u) return STDIC_ERR_INVALID_ARG;
    if (cap < need) return STDIC_ERR_BUFFER_TOO_SMALL;
    got = vsutf_encode(cp, out, cap);
    if (got == 0u) return STDIC_ERR_INVALID_DATA;
    if (written) *written = got;
    return STDIC_OK;
}

stdic_status_t stdic_encoding_decode_cp(const uint8_t* in, size_t n,
                                        int vsutf, sucs_ex_char_t* out_cp,
                                        size_t* consumed)
{
    sucs_ex_char_t cp;
    size_t used;
    if (!in || !out_cp) return STDIC_ERR_INVALID_ARG;
    used = vsutf_decode(in, n, &cp);
    if (used == 0u) return STDIC_ERR_INVALID_DATA;
    if (!vsutf && cp > BASE_MAX) return STDIC_ERR_INVALID_DATA;
    /* vsutf_codepoint_length reports 0 for the trap range, which the
     * decoder rejects; double-check the decoded value is encodable. */
    if (!encodable(cp, vsutf)) return STDIC_ERR_INVALID_DATA;
    *out_cp = cp;
    if (consumed) *consumed = used;
    return STDIC_OK;
}

size_t stdic_encoding_encoded_length(const sucs_ex_char_t* in, size_t n,
                                     int vsutf)
{
    size_t i, total = 0u;
    if (n > 0u && !in) return (size_t)-1;
    for (i = 0; i < n; i++) total += stdic_encoding_length(in[i], vsutf);
    /* Any unencodable codepoint contributed 0; detect by re-check. */
    for (i = 0; i < n; i++)
        if (!encodable(in[i], vsutf)) return (size_t)-1;
    return total;
}

stdic_status_t stdic_encoding_encode(const sucs_ex_char_t* in, size_t n,
                                     int vsutf, uint8_t* out, size_t cap,
                                     size_t* out_len)
{
    size_t total, i, off = 0u;
    if (n > 0u && !in) return STDIC_ERR_INVALID_ARG;
    if (n > 0u && !out) return STDIC_ERR_INVALID_ARG;
    total = stdic_encoding_encoded_length(in, n, vsutf);
    if (total == (size_t)-1) return STDIC_ERR_INVALID_ARG;
    if (cap < total) return STDIC_ERR_BUFFER_TOO_SMALL;
    for (i = 0; i < n; i++) {
        size_t w = 0u;
        stdic_status_t st = stdic_encoding_encode_cp(
            in[i], vsutf, out + off, cap - off, &w);
        if (st != STDIC_OK) return st; /* unreachable after measuring */
        off += w;
    }
    if (out_len) *out_len = off;
    return STDIC_OK;
}

size_t stdic_encoding_decoded_count(const uint8_t* in, size_t n, int vsutf)
{
    size_t i = 0u, count = 0u;
    if (n > 0u && !in) return (size_t)-1;
    while (i < n) {
        sucs_ex_char_t cp;
        size_t used = 0u;
        if (stdic_encoding_decode_cp(in + i, n - i, vsutf, &cp, &used) != STDIC_OK)
            return (size_t)-1;
        i += used;
        count++;
    }
    return count;
}

stdic_status_t stdic_encoding_decode(const uint8_t* in, size_t n,
                                     int vsutf, sucs_ex_char_t* out,
                                     size_t cap, size_t* out_len)
{
    size_t count, i = 0u, done = 0u;
    if (n > 0u && !in) return STDIC_ERR_INVALID_ARG;
    if (n > 0u && !out) return STDIC_ERR_INVALID_ARG;
    count = stdic_encoding_decoded_count(in, n, vsutf);
    if (count == (size_t)-1) return STDIC_ERR_INVALID_DATA;
    if (cap < count) return STDIC_ERR_BUFFER_TOO_SMALL;
    while (i < n) {
        size_t used = 0u;
        stdic_status_t st = stdic_encoding_decode_cp(in + i, n - i, vsutf,
                                                     &out[done], &used);
        if (st != STDIC_OK) return st; /* unreachable after measuring */
        i += used;
        done++;
    }
    if (out_len) *out_len = done;
    return STDIC_OK;
}
