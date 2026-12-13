#ifndef STDIC_STDIC_ENCODING_H
#define STDIC_STDIC_ENCODING_H

/* SUStdIClib — SuperUnicode text encoding conversion.
 *
 * The encodings here are SuperUnicode's own transformation formats,
 * implemented by the existing SUTF/vSUTF libraries. The SUTF-8 regime is the only byte-string encoding here: SUStdIClib
 * text interchange is SUTF (see docs/stdic/README.md).
 *
 *   - SUTF-8: Base SUCS 31-bit space, 1-6 byte frames (values above
 *     U+10FFFF-equivalent use the 5/6-byte SUTF-8 frames). Implemented
 *     by the vSUTF fast path, whose Base regime is byte-for-byte
 *     SUTF-8 by construction.
 *   - vSUTF: the full 64-bit ExtSUCS fast path (Base regime plus the
 *     0xFE + 8-byte frame). Arbitrary-precision (>64-bit) values belong
 *     to the ExtSUCS library directly and are out of scope here.
 *
 * SUTF-16/4/2 word and symbol transforms remain in the sutf/ library
 * (sutf_static) and are intentionally not re-wrapped here.
 *
 * All functions are freestanding and allocation-free. Bulk converters
 * validate and measure before writing: on error the output buffer and
 * *out_len are unchanged.
 */

#include <stddef.h>
#include <stdint.h>

#include "stdic/stdic_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ── Single codepoint ─────────────────────────────────────────────── */
/* Encoded length in bytes for `cp` under `vsutf` (nonzero selects
 * vSUTF, zero selects SUTF-8); 0 when cp cannot be encoded in that
 * format (SUTF-8: cp > 0x7FFFFFFF or in the trap range; either format:
 * trap-range values). */
size_t stdic_encoding_length(sucs_ex_char_t cp, int vsutf);

/* Encode one codepoint. *written (when non-NULL) receives bytes used.
 * INVALID_ARG for unencodable cp, BUFFER_TOO_SMALL for short out. */
stdic_status_t stdic_encoding_encode_cp(sucs_ex_char_t cp, int vsutf,
                                        uint8_t* out, size_t cap,
                                        size_t* written);

/* Decode one codepoint from the first frame in `in[0..n)`.
 * *consumed (when non-NULL) receives bytes used; *out_cp is unchanged
 * on error. Truncated/malformed frames are STDIC_ERR_INVALID_DATA. */
stdic_status_t stdic_encoding_decode_cp(const uint8_t* in, size_t n,
                                        int vsutf, sucs_ex_char_t* out_cp,
                                        size_t* consumed);

/* ── Bulk string conversion ───────────────────────────────────────── */
/* Encode a codepoint string. `cap` counts output bytes; *out_len
 * receives bytes written. Unchanged output on error. */
stdic_status_t stdic_encoding_encode(const sucs_ex_char_t* in, size_t n,
                                     int vsutf, uint8_t* out, size_t cap,
                                     size_t* out_len);

/* Decode a byte string. `cap` counts output codepoints; *out_len
 * receives codepoints written. Unchanged output on error. */
stdic_status_t stdic_encoding_decode(const uint8_t* in, size_t n,
                                     int vsutf, sucs_ex_char_t* out,
                                     size_t cap, size_t* out_len);

/* Measure without converting: encoded byte length of `in`, or
 * (size_t)-1 when any codepoint is unencodable in the format. */
size_t stdic_encoding_encoded_length(const sucs_ex_char_t* in, size_t n,
                                     int vsutf);

/* Count codepoints in an encoded string, or (size_t)-1 when malformed. */
size_t stdic_encoding_decoded_count(const uint8_t* in, size_t n, int vsutf);

#ifdef __cplusplus
}
#endif

#endif /* STDIC_STDIC_ENCODING_H */
