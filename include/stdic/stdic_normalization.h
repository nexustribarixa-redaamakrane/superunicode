#ifndef STDIC_STDIC_NORMALIZATION_H
#define STDIC_STDIC_NORMALIZATION_H

/* SUStdIClib - Unicode normalization (UAX #15 analog) via SUCF
 * (SUAS-004): NFC, NFD, NFKC, and NFKD over the full 64-bit codepoint
 * space. NFKC/NFKD use the curated compatibility-decomposition table in
 * SUCF (DerivedNormalizationProps representative mappings); this is a
 * pragmatic subset of full Unicode compatibility data, not the complete
 * UCD. See docs/stdic/ROADMAP.md for the coverage note.
 */

#include <stdbool.h>
#include <stddef.h>

#include "stdic/stdic_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    STDIC_NORM_NFC  = 0,
    STDIC_NORM_NFD  = 1,
    STDIC_NORM_NFKC = 2,
    STDIC_NORM_NFKD = 3
} stdic_normalization_form_t;

/* Normalize `in` into `out` (cap in codepoints). `*out_len` receives the
 * output length. SUCF requires cap >= in length up front (decomposition
 * can expand); when the true output exceeds cap the result is
 * STDIC_ERR_BUFFER_TOO_SMALL. NOTE: unlike most stdic operations, SUCF
 * may have partially written `out` when it reports BUFFER_TOO_SMALL;
 * callers must not consume `out` on any error. `out` may alias `in`
 * only when the caller has proven the form does not expand (NFC with a
 * composing input still rewrites in place safely through SUCF). */
stdic_status_t stdic_normalize(stdic_normalization_form_t form,
                               const sucs_ex_char_t* in, size_t n,
                               sucs_ex_char_t* out, size_t cap,
                               size_t* out_len);

/* True when `in` is already in `form`. Returns false on invalid form
 * or NULL input with nonzero length. */
bool stdic_is_normalized(stdic_normalization_form_t form,
                         const sucs_ex_char_t* in, size_t n);

/* Canonical equivalence: true when NFC(a) == NFC(b) codepoint-exactly.
 * Implemented by normalizing both into caller scratch buffers; returns
 * false on any error (NULL with nonzero length, or scratch overflow)
 * rather than guessing. */
bool stdic_string_canonical_equal(const sucs_ex_char_t* a, size_t an,
                                  const sucs_ex_char_t* b, size_t bn,
                                  sucs_ex_char_t* scratch_a, size_t capa,
                                  sucs_ex_char_t* scratch_b, size_t capb);

#ifdef __cplusplus
}
#endif

#endif /* STDIC_STDIC_NORMALIZATION_H */
