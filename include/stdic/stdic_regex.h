#ifndef STDIC_STDIC_REGEX_H
#define STDIC_STDIC_REGEX_H

/* SUStdIClib — regular expressions over SRE (SUTS-002).
 *
 * Patterns are the SRE ASCII-meta grammar (non-ASCII literals via
 * \u{...} escapes; see SUTS-002). Matching is SRE's single-pass,
 * linear, zero-allocation automaton over sucs_ex_char_t codepoints:
 * no backtracking, and no capture groups (the SRE engine reports whole
 * match spans only, so replacement templates support $0 and $$).
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "stdic/stdic_types.h"
#include "suts/suts_sre.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Compiled pattern. Alias of the SRE automaton (caller-owned storage). */
typedef suts_sre_compiled_dfa_t stdic_regex_t;

/* One whole-match span [start, end) in codepoint offsets. */
typedef struct {
    size_t start;
    size_t end;
} stdic_regex_match_t;

typedef enum {
    STDIC_REGEX_IGNORE_CASE = 0x01, /* SRE case-fold matching      */
    STDIC_REGEX_MULTILINE   = 0x10, /* ^/$ at line boundaries      */
    STDIC_REGEX_MATCH_SCP   = 0x02  /* match SCP codepoints in-band */
} stdic_regex_flag_t;

/* Compile `pattern` (bytes, length-bounded; ASCII meta grammar).
 * Bad pattern is STDIC_ERR_PARSE. Flags are a bitwise OR of
 * stdic_regex_flag_t values (0 = none). */
stdic_status_t stdic_regex_compile(const char* pattern, size_t len,
                                   uint32_t flags, stdic_regex_t* out);

/* Unanchored leftmost-longest search at or after `start`.
 * STDIC_NOT_FOUND when nothing matches. */
stdic_status_t stdic_regex_search(const stdic_regex_t* re,
                                  const sucs_ex_char_t* text, size_t len,
                                  size_t start,
                                  stdic_regex_match_t* out_match);

/* Anchored match beginning exactly at `start`. */
stdic_status_t stdic_regex_match_at(const stdic_regex_t* re,
                                    const sucs_ex_char_t* text, size_t len,
                                    size_t start,
                                    stdic_regex_match_t* out_match);

/* All successive non-overlapping matches from `start`, left to right.
 * An empty match advances the scan by one codepoint. `*out_count`
 * receives the number stored (or required, with
 * STDIC_ERR_BUFFER_TOO_SMALL, when cap is short). */
stdic_status_t stdic_regex_find_all(const stdic_regex_t* re,
                                    const sucs_ex_char_t* text, size_t len,
                                    size_t start,
                                    stdic_regex_match_t* out, size_t cap,
                                    size_t* out_count);

/* Replace every match with `replacement`, a template over codepoints:
 * "$0" inserts the whole match, "$$" inserts a literal '$'; a '$'
 * followed by anything else is copied literally. out_len receives the
 * result length; output is unchanged on error. */
stdic_status_t stdic_regex_replace(const stdic_regex_t* re,
                                   const sucs_ex_char_t* text, size_t len,
                                   const sucs_ex_char_t* replacement,
                                   size_t replacement_len,
                                   sucs_ex_char_t* out, size_t cap,
                                   size_t* out_len);

/* True when `text` contains a match anywhere. */
bool stdic_regex_test(const stdic_regex_t* re,
                      const sucs_ex_char_t* text, size_t len);

#ifdef __cplusplus
}
#endif

#endif /* STDIC_STDIC_REGEX_H */
