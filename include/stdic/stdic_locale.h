#ifndef STDIC_STDIC_LOCALE_H
#define STDIC_STDIC_LOCALE_H

/* SUStdIClib — locale identification, canonicalization, fallback, and
 * display names, over the SLDF Core registry (SUTS-003 Phase 1/2).
 *
 * A locale tag is a NUL-terminated ASCII BCP 47-style identifier
 * (`language[-Script][-Territory][-variant]*`, plus the `root` tag), as
 * in SLDF Core. Tags are identifiers, not SuperUnicode text: they are
 * the byte-string keys SLDF itself uses. All formatted text output is
 * codepoints (sucs_ex_char_t); only identifiers and SLDF-owned display
 * byte strings (see stdic_locale_display_name) are char data.
 *
 * Scope (0.1.0): the SLDF Core registry as compiled. Natural-language
 * locales only — no locale is registered by SUStdIClib itself.
 */

#include <stdbool.h>
#include <stddef.h>

#include "stdic/stdic_types.h"
#include "suts/suts_sldf_core.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Parsed locale identity. Alias of the SLDF Core type so callers can
 * pass records between layers without copying. */
typedef sldf_locale_id_t stdic_locale_id_t;

/* Maximum canonical tag length including NUL (SLDF Core limit). */
#define STDIC_LOCALE_MAX_TAG 64U

/* ── Validation / parsing / canonicalization ──────────────────────── */
bool stdic_locale_id_valid(const char* tag);
stdic_status_t stdic_locale_parse(const char* tag, stdic_locale_id_t* out);
stdic_status_t stdic_locale_format_id(const stdic_locale_id_t* id,
                                      char* out, size_t cap);
/* Canonical form (language lower, script titlecase, territory upper,
 * variants sorted; registered aliases resolved). A structurally valid
 * but unregistered tag canonicalizes without error. */
stdic_status_t stdic_locale_canonicalize(const char* tag,
                                         char* out, size_t cap);

/* ── Registry ─────────────────────────────────────────────────────── */
size_t stdic_locale_count(void);
/* Canonical tag of registry record `index` copied to out; false when
 * index is out of range or the buffer is too small. */
bool stdic_locale_tag_at(size_t index, char* out, size_t cap);
/* True when `tag` (or a registered alias) names a compiled record. */
bool stdic_locale_is_available(const char* tag);
/* Best available canonical tag for a desired tag (exact match, then
 * closest registered locale, root last). False only for malformed tag
 * or too-small buffer. */
bool stdic_locale_best_match(const char* tag, char* out, size_t cap);

/* ── Fallback / inheritance ───────────────────────────────────────── */
/* Immediate structural parent: drops last variant, then territory,
 * then script, then language -> "root". Root has no parent
 * (STDIC_NOT_FOUND). */
stdic_status_t stdic_locale_parent(const char* tag, char* out, size_t cap);
/* The full fallback chain of `tag`: canonical tag, then each parent
 * down to and including "root". Each row is STDIC_LOCALE_MAX_TAG bytes.
 * `*out_count` receives the chain length; on BUFFER_TOO_SMALL the
 * buffer limit is STDIC_ERR_BUFFER_TOO_SMALL and *out_count is set to
 * the required length when out_count is non-NULL. */
stdic_status_t stdic_locale_fallback_chain(
    const char* tag, char (*out)[STDIC_LOCALE_MAX_TAG], size_t cap,
    size_t* out_count);
bool stdic_locale_is_ancestor(const char* ancestor, const char* descendant);

/* Maximize via SLDF supplemental likely-subtags (e.g. "en" -> "en_Latn_US"
 * in canonical hyphen form). NOT_FOUND when no likely-subtag data. */
stdic_status_t stdic_locale_maximize(const char* tag, char* out, size_t cap);

/* Minimize: inverse of maximize. Given a fully-specified tag, returns the
 * minimal tag that would maximize to it (e.g. "en_Latn_US" -> "en").
 * Attempts to drop script and territory when they match likely-subtag data.
 * NOT_FOUND when no minimization is possible. */
stdic_status_t stdic_locale_minimize(const char* tag, char* out, size_t cap);

/* ── Locale identification ──────────────────────────────────────────── */
/* Extract the language subtag from a parsed locale id. Returns false when
 * id is NULL or out is NULL or cap is too small. */
bool stdic_locale_language(const stdic_locale_id_t* id, char* out, size_t cap);
/* Extract the script subtag. Returns false when id is NULL, out is NULL,
 * cap is too small, or no script is present. */
bool stdic_locale_script(const stdic_locale_id_t* id, char* out, size_t cap);
/* Extract the territory subtag. Returns false when id is NULL, out is NULL,
 * cap is too small, or no territory is present. */
bool stdic_locale_territory(const stdic_locale_id_t* id, char* out, size_t cap);

/* ── Display names and direction ──────────────────────────────────── */
/* Localized display name for `target_locale` in `display_locale`,
 * written as an SLDF byte string (the SUTS-003 data layer's own
 * representation), NUL-terminated into out (cap includes the NUL).
 * Example: display "en", target "de-DE" -> "German (Germany)".
 * Returns NOT_FOUND when no display data exists. This is the one place
 * SUStdIClib surfaces SLDF's byte-string data; SuperUnicode text output
 * everywhere else is codepoints via SUTF (see stdic_encoding.h). */
stdic_status_t stdic_locale_display_name(const char* display_locale,
                                         const char* target_locale,
                                         char* out, size_t cap);

typedef enum {
    STDIC_TEXT_DIRECTION_LTR = 0,
    STDIC_TEXT_DIRECTION_RTL = 1
} stdic_text_direction_t;

/* Inherited layout direction for a locale (SLDF General). Unknown or
 * root locales report LTR, mirroring SLDF's own default. */
stdic_text_direction_t stdic_locale_text_direction(const char* locale);

#ifdef __cplusplus
}
#endif

#endif /* STDIC_STDIC_LOCALE_H */
