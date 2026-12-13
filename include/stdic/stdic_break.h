#ifndef STDIC_STDIC_BREAK_H
#define STDIC_STDIC_BREAK_H

/* SUStdIClib — text boundary analysis.
 *
 * Grapheme-cluster, word, and sentence boundaries delegate to STS
 * (SUAS-006); line-break opportunities delegate to SBR (SUAS-003).
 * Both engines are single-pass, zero-allocation, and locale-independent
 * in 0.1.0: a non-NULL locale argument is validated as a tag (and must
 * canonicalize) but does not tailor the rules. That matches SLDF
 * General's own segmentation note. Locale-tailored segmentation is a
 * roadmap item (docs/stdic/ROADMAP.md), not a hidden default.
 *
 * Offsets are codepoint indices. A segment is the half-open range
 * [start, end) between consecutive boundaries.
 */

#include <stdbool.h>
#include <stddef.h>

#include "stdic/stdic_types.h"
#include "suas/suas_sts.h"
#include "suas/suas_sbr.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    STDIC_BREAK_GRAPHEME = 0, /* SUAS_STS_LEVEL_GRAPHEME */
    STDIC_BREAK_WORD     = 1, /* SUAS_STS_LEVEL_WORD     */
    STDIC_BREAK_SENTENCE = 2, /* SUAS_STS_LEVEL_SENTENCE */
    STDIC_BREAK_LINE     = 3  /* SUAS-003 SBR line breaks */
} stdic_break_level_t;

/* Streaming iterator over the segments of one text. */
typedef struct {
    const sucs_ex_char_t* text;
    size_t                length;
    size_t                pos;      /* next codepoint to consume      */
    size_t                seg_start;
    stdic_break_level_t   level;
    suas_sts_state_t      sts;      /* grapheme/word/sentence engine  */
    suas_sbr_state_t      sbr;      /* line engine                    */
    suas_sbr_options_t    sbr_options;
    bool                  done;
} stdic_break_iterator_t;

/* Initialize an iterator. `locale` NULL means no validation; non-NULL
 * must be a well-formed locale tag (STDIC_ERR_BAD_TAG otherwise). */
stdic_status_t stdic_break_init(stdic_break_iterator_t* it,
                                const char* locale,
                                stdic_break_level_t level,
                                const sucs_ex_char_t* text, size_t length);

/* Advance to the next segment. Returns true and writes its
 * [start, end) range (either may be NULL to discard) while segments
 * remain; false at end of text. Empty text yields no segments. */
bool stdic_break_next(stdic_break_iterator_t* it,
                      size_t* out_start, size_t* out_end);

/* One-shot boundary offsets: `out_offsets` receives segment-start
 * offsets in 1..length (length included as the end sentinel when
 * length > 0); `*out_count` receives their number and is unchanged on
 * error except BUFFER_TOO_SMALL, which still reports the required
 * count through *out_count when non-NULL. Empty text yields count 0. */
stdic_status_t stdic_break_boundaries(const char* locale,
                                      stdic_break_level_t level,
                                      const sucs_ex_char_t* text,
                                      size_t length,
                                      size_t* out_offsets, size_t cap,
                                      size_t* out_count);

/* Number of segments (grapheme clusters / words / sentences / lines)
 * in `text`; 0 for empty text, (size_t)-1 for invalid arguments. */
size_t stdic_break_segment_count(const char* locale,
                                 stdic_break_level_t level,
                                 const sucs_ex_char_t* text, size_t length);

#ifdef __cplusplus
}
#endif

#endif /* STDIC_STDIC_BREAK_H */
