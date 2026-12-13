/* SUStdIClib — boundary analysis over STS (SUAS-006) and SBR (SUAS-003).
 * Locale is validated but not yet used to tailor rules (see header). */

#include "stdic/stdic_break.h"
#include "stdic/stdic_locale.h"

static suas_sts_level_t sts_level(stdic_break_level_t level)
{
    switch (level) {
    case STDIC_BREAK_WORD:     return SUAS_STS_LEVEL_WORD;
    case STDIC_BREAK_SENTENCE: return SUAS_STS_LEVEL_SENTENCE;
    default:                   return SUAS_STS_LEVEL_GRAPHEME;
    }
}

stdic_status_t stdic_break_init(stdic_break_iterator_t* it,
                                const char* locale,
                                stdic_break_level_t level,
                                const sucs_ex_char_t* text, size_t length)
{
    if (!it) return STDIC_ERR_INVALID_ARG;
    if (level != STDIC_BREAK_GRAPHEME && level != STDIC_BREAK_WORD &&
        level != STDIC_BREAK_SENTENCE && level != STDIC_BREAK_LINE)
        return STDIC_ERR_INVALID_ARG;
    if (length > 0u && !text) return STDIC_ERR_INVALID_ARG;
    if (locale && !stdic_locale_id_valid(locale)) return STDIC_ERR_BAD_TAG;
    it->text = text;
    it->length = length;
    it->pos = 0u;
    it->seg_start = 0u;
    it->level = level;
    it->done = (length == 0u);
    suas_sts_init(&it->sts, sts_level(level));
    suas_sbr_options_default(&it->sbr_options);
    suas_sbr_state_init(&it->sbr);
    return STDIC_OK;
}

/* Boundary-before-current test for the next codepoint at it->pos. */
static bool boundary_before(stdic_break_iterator_t* it, sucs_ex_char_t cp)
{
    if (it->level == STDIC_BREAK_LINE) {
        suas_sbr_status_t st =
            suas_sbr_process_codepoint(&it->sbr, cp, &it->sbr_options);
        /* First codepoint seeds (MUST_BREAK) but is not a boundary
         * inside the text; pos==0 suppresses it in the caller. */
        return st == SUAS_BRK_MUST_BREAK || st == SUAS_BRK_CAN_BREAK ||
               st == SUAS_BRK_ALPHANUM_BREAK;
    }
    {
        suas_sts_boundary_t b = suas_sts_evaluate(&it->sts, cp);
        return b == SUAS_STS_BOUNDARY_MUST || b == SUAS_STS_BOUNDARY_ALLOW;
    }
}

bool stdic_break_next(stdic_break_iterator_t* it,
                      size_t* out_start, size_t* out_end)
{
    if (!it || it->done) return false;
    while (it->pos < it->length) {
        sucs_ex_char_t cp = it->text[it->pos];
        bool boundary = boundary_before(it, cp);
        it->pos++;
        if (boundary && it->seg_start < it->pos - 1u) {
            size_t end = it->pos - 1u;
            if (out_start) *out_start = it->seg_start;
            if (out_end) *out_end = end;
            it->seg_start = end;
            return true;
        }
        if (boundary && it->seg_start == it->pos - 1u && it->pos - 1u == 0u) {
            /* Start-of-text boundary: segment still begins at 0. */
            continue;
        }
    }
    it->done = true;
    if (it->seg_start < it->length) {
        if (out_start) *out_start = it->seg_start;
        if (out_end) *out_end = it->length;
        it->seg_start = it->length;
        return true;
    }
    return false;
}

stdic_status_t stdic_break_boundaries(const char* locale,
                                      stdic_break_level_t level,
                                      const sucs_ex_char_t* text,
                                      size_t length,
                                      size_t* out_offsets, size_t cap,
                                      size_t* out_count)
{
    stdic_break_iterator_t it;
    stdic_status_t st;
    size_t count = 0u, start, end;
    if (length > 0u && (!text || !out_offsets)) return STDIC_ERR_INVALID_ARG;
    if (length == 0u) { if (out_count) *out_count = 0u; return STDIC_OK; }
    st = stdic_break_init(&it, locale, level, text, length);
    if (st != STDIC_OK) return st;
    while (stdic_break_next(&it, &start, &end)) {
        (void)start;
        if (count < cap) out_offsets[count] = end;
        count++;
    }
    if (out_count) *out_count = count;
    return count <= cap ? STDIC_OK : STDIC_ERR_BUFFER_TOO_SMALL;
}

size_t stdic_break_segment_count(const char* locale,
                                 stdic_break_level_t level,
                                 const sucs_ex_char_t* text, size_t length)
{
    stdic_break_iterator_t it;
    size_t count = 0u, s, e;
    if (stdic_break_init(&it, locale, level, text, length) != STDIC_OK)
        return (size_t)-1;
    while (stdic_break_next(&it, &s, &e)) count++;
    return count;
}
