#ifndef STDIC_STDIC_TRANSLITERATION_H
#define STDIC_STDIC_TRANSLITERATION_H

/* SUStdIClib — rule-based transliteration mechanism.
 *
 * 0.1.0 ships the MECHANISM only: caller-supplied sequence mapping
 * rules, longest-match applied left to right, with an optional reverse
 * direction. No built-in script/language transliteration tables ship
 * in this release, because none exist in the ecosystem data yet
 * (SLDF local transforms are deferred upstream). Inventing tables
 * would be fabrication; providing a tested generic engine that
 * applications and the 0.2.0 data layer can feed is not. See
 * docs/stdic/ROADMAP.md.
 *
 * Unmatched codepoints copy through unchanged. Rule sources must be
 * non-empty; equal-length matches keep the earliest rule. Reverse mode
 * swaps source and target of every rule (useful only when the forward
 * mapping is injective enough for the caller's data).
 */

#include <stdbool.h>
#include <stddef.h>

#include "stdic/stdic_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    const sucs_ex_char_t* from;
    size_t                from_len;
    const sucs_ex_char_t* to;
    size_t                to_len;
} stdic_translit_rule_t;

typedef struct {
    bool reverse;
} stdic_translit_options_t;

/* Transliterate `in` into `out` (cap in codepoints; *out_len receives
 * the result length; unchanged on error). `rules` may be NULL only
 * when count is 0 (identity copy). A rule with a NULL/empty `from`
 * (or, in reverse mode, NULL/empty `to`) is STDIC_ERR_INVALID_ARG. */
stdic_status_t stdic_transliterate(const stdic_translit_rule_t* rules,
                                   size_t rule_count,
                                   const stdic_translit_options_t* options,
                                   const sucs_ex_char_t* in, size_t n,
                                   sucs_ex_char_t* out, size_t cap,
                                   size_t* out_len);

/* Reverse-direction convenience (options = { reverse = true }). */
stdic_status_t stdic_transliterate_reverse(const stdic_translit_rule_t* rules,
                                           size_t rule_count,
                                           const sucs_ex_char_t* in, size_t n,
                                           sucs_ex_char_t* out, size_t cap,
                                           size_t* out_len);

#ifdef __cplusplus
}
#endif

#endif /* STDIC_STDIC_TRANSLITERATION_H */
