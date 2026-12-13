#ifndef STDIC_STDIC_TYPES_H
#define STDIC_STDIC_TYPES_H

/* SUStdIClib — SuperUnicode Standard International Components Library
 * (SUSICL), SuperUnicode 0.1.0.
 *
 * The ICU counterpart of the SuperUnicode ecosystem: a freestanding C99
 * integration layer over the existing engines. SUStdIClib coordinates and
 * exposes higher-level internationalization facilities; it does not
 * reimplement them:
 *
 *   - character properties / case ..... SRE property tables (SUTS-002)
 *   - normalization ................... SUCF (SUAS-004)
 *   - text segmentation / line break .. STS (SUAS-006) / SBR (SUAS-003)
 *   - bidirectional text .............. SDF (SUAS-001)
 *   - collation ....................... SUCA (SUTS-001) via SLDF collation
 *   - regular expressions ............. SRE (SUTS-002)
 *   - locale data, number/date/resource formatting ... SLDF (SUTS-003)
 *   - vSUTF encoding .................. ExtSUCS vSUTF
 *
 * Scope of this release (SuperUnicode 0.1.0): natural languages only.
 * Constructed-language (conlang) registration, custom orthographies,
 * conlang collation/transliteration, and conlang locales are planned for
 * SuperUnicode 0.2.0 and are NOT implemented here; see
 * docs/stdic/ROADMAP.md. No conlang API exists in 0.1.0 by design.
 *
 * Conventions (shared with SUAS/SUTS):
 *   - codepoints are 64-bit `sucs_ex_char_t` (Base SUCS is the 31-bit
 *     subset) unless a module documents a 31-bit domain (bidi);
 *   - text is length-bounded codepoint arrays, never assumed
 *     NUL-terminated; callers own every buffer; zero heap allocation;
 *   - fallible operations return `stdic_status_t` and, except where a
 *     module says otherwise, leave output buffers and `*out_len`
 *     unchanged on error.
 */

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ── Version ──────────────────────────────────────────────────────── */
#define STDIC_VERSION_MAJOR 0
#define STDIC_VERSION_MINOR 1
#define STDIC_VERSION_PATCH 0
#define STDIC_VERSION_STRING "0.1.0"

/* SuperUnicode release this library ships with. Constructed-language
 * support begins with SuperUnicode 0.2.0 (see docs/stdic/ROADMAP.md). */
#define STDIC_SUPERUNICODE_VERSION_STRING "SuperUnicode 0.1.0"

/* ── 64-bit ExtSUCS codepoint type (guarded to coexist) ───────────── */
#ifndef EXTSUCS_CHAR_T_DEFINED
#define EXTSUCS_CHAR_T_DEFINED
typedef uint64_t sucs_ex_char_t;
#endif

/* ── Status codes ───────────────────────────────────────────────────
 * Negative values are errors. NOT_FOUND is non-negative and means the
 * operation completed but found nothing (regex search, resource id). */
typedef enum {
    STDIC_OK                    =  0,
    STDIC_NOT_FOUND             =  1,
    STDIC_ERR_INVALID_ARG       = -1, /* NULL/bad argument, bad value   */
    STDIC_ERR_BUFFER_TOO_SMALL  = -2, /* caller capacity insufficient   */
    STDIC_ERR_BAD_TAG           = -3, /* malformed locale tag           */
    STDIC_ERR_UNSUPPORTED       = -4, /* capability not in this release */
    STDIC_ERR_INVALID_DATA      = -5, /* malformed text/encoding data   */
    STDIC_ERR_PARSE             = -6  /* pattern or number parse failure */
} stdic_status_t;

/* ── Length-bounded text view ───────────────────────────────────────
 * A view borrows its codepoints; nothing here owns or frees storage. */
typedef struct {
    const sucs_ex_char_t* data;
    size_t                length;
} stdic_ustring_t;

/* Convenience constructor values: STDIC_USTRING(arr, n) builds a view. */
#define STDIC_USTRING(ptr, len_) \
    ((stdic_ustring_t){ (ptr), (len_) })

/* ── Library identity ─────────────────────────────────────────────── */
/* Static, NUL-terminated version strings; never NULL. */
const char* stdic_version_string(void);
const char* stdic_superunicode_version_string(void);

/* Canonical static name of a status code ("STDIC_OK", ...); never NULL,
 * "STDIC_ERR_UNKNOWN" for values outside the enum. */
const char* stdic_status_name(stdic_status_t status);

/* True when a locale tag should receive Turkish/Azeri i-casing tailoring
 * in this release (language subtag "tr" or "az", case-insensitive). */
bool stdic_locale_is_turkic(const char* locale);

#ifdef __cplusplus
}
#endif

#endif /* STDIC_STDIC_TYPES_H */
