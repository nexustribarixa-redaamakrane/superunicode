#ifndef STDIC_STDIC_BIDI_H
#define STDIC_STDIC_BIDI_H

/* SUStdIClib — bidirectional text over SDF (SUAS-001, full UAX #9
 * processing model).
 *
 * Domain note: the SDF paragraph resolver works on 31-bit Base SUCS
 * codepoints (uint32_t). SUStdIClib strings are 64-bit, so resolve
 * validates every codepoint <= 0x7FFFFFFF (STDIC_ERR_INVALID_ARG
 * otherwise) and needs a caller 32-bit scratch copy of the input —
 * there is no silent truncation. ExtSUCS >31-bit bidi resolution is a
 * roadmap item (docs/stdic/ROADMAP.md).
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "stdic/stdic_types.h"
#include "suas/suas_sdf.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    STDIC_BIDI_AUTO = 0, /* first-strong paragraph direction (P2/P3) */
    STDIC_BIDI_LTR  = 1,
    STDIC_BIDI_RTL  = 2
} stdic_bidi_para_dir_t;

/* Bidirectional character class, mirroring SUAS_SDF_BIDI_* values. */
typedef suas_sdf_bidi_class_t stdic_bidi_class_t;

/* Per-codepoint resolved result, in logical order. */
typedef struct {
    sucs_ex_char_t     cp;
    stdic_bidi_class_t cls;
    uint8_t            level;    /* resolved embedding level 0..126 */
    bool               mirrored; /* glyph must be mirrored (L4)     */
    bool               removed;  /* removed by X9 (not rendered)    */
} stdic_bidi_run_t;

/* Classify one codepoint (must be <= 0x7FFFFFFF). */
stdic_status_t stdic_bidi_classify(sucs_ex_char_t cp,
                                   stdic_bidi_class_t* out_cls);

/* Mirrored counterpart (L4). Non-mirrorable: *paired == cp,
 * *mirrored == false. cp must be <= 0x7FFFFFFF. */
stdic_status_t stdic_bidi_mirror_pair(sucs_ex_char_t cp,
                                      sucs_ex_char_t* paired, bool* mirrored);

/* Resolve one paragraph.
 *   scratch32:   caller buffer of `len` uint32_t (the 31-bit copy).
 *   run_scratch: caller buffer of `len` SDF runs (SDF's output layout;
 *                converted into `out` afterwards — the two layouts are
 *                deliberately not aliased).
 *   out:         caller buffer of `len` stdic runs, logical order.
 *   visual:      optional caller buffer of `len` ints receiving the
 *                visual-order index permutation (L1-L2), or NULL.
 *   out_para_level: optional resolved paragraph embedding level.
 * Paragraphs are single runs: split input at paragraph separators
 * (U+2029 etc.) yourself; SDF resolves each slice independently. */
stdic_status_t stdic_bidi_resolve(const sucs_ex_char_t* text, size_t len,
                                  stdic_bidi_para_dir_t para_dir,
                                  uint32_t* scratch32,
                                  suas_sdf_run_t* run_scratch,
                                  stdic_bidi_run_t* out,
                                  int* visual,
                                  uint8_t* out_para_level);

/* Convenience: resolved paragraph level only (AUTO direction). Needs
 * the same scratch buffers as resolve; returns false on error. */
bool stdic_bidi_paragraph_level(const sucs_ex_char_t* text, size_t len,
                                uint32_t* scratch32,
                                suas_sdf_run_t* run_scratch,
                                stdic_bidi_run_t* out,
                                uint8_t* out_level);

#ifdef __cplusplus
}
#endif

#endif /* STDIC_STDIC_BIDI_H */
