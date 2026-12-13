#ifndef STDIC_STDIC_COLLATION_H
#define STDIC_STDIC_COLLATION_H

/* SUStdIClib — locale-sensitive collation.
 *
 * Ordering itself is SUCA (SUTS-001); locale settings (strength,
 * alternate, case-first, backward secondary, ...) come from SLDF
 * collation records (SUTS-003 Phase 5) keyed by locale tag and collation
 * type ("standard" when type is NULL). Strings are sucs_ex_char_t
 * arrays. Conlang-specific collation is planned for SuperUnicode
 * 0.2.0 (docs/stdic/ROADMAP.md); in 0.1.0 every locale resolves through
 * the SLDF collation registry exactly like a natural language.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "stdic/stdic_types.h"
#include "suts/suts_suca.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Comparison strength, mirroring SUCA/SLDF levels 1..5. */
typedef enum {
    STDIC_COLLATION_PRIMARY    = 1, /* base letters only          */
    STDIC_COLLATION_SECONDARY  = 2, /* + accents                  */
    STDIC_COLLATION_TERTIARY   = 3, /* + case/variants (default)  */
    STDIC_COLLATION_QUATERNARY = 4, /* + punctuation (shifted)    */
    STDIC_COLLATION_IDENTICAL  = 5  /* + identical-level tiebreak */
} stdic_collation_strength_t;

/* Effective collation settings for a locale+type. `suca` is ready to
 * pass to suts_suca_*; `numeric` is the recorded SLDF numeric-sorting
 * flag (SUCA numeric extension is deferred upstream, so the flag is
 * reported but does not yet change ordering). */
typedef struct {
    suts_suca_options_t suca;
    uint8_t             numeric;
} stdic_collation_options_t;

/* Resolve effective options for locale+type (type NULL = "standard").
 * Inherited through the SLDF locale chain like other SLDF facades. */
stdic_status_t stdic_collation_options(const char* locale, const char* type,
                                       stdic_collation_options_t* out);

/* Locale-sensitive compare: *result receives -1/0/+1. */
stdic_status_t stdic_collation_compare(const char* locale, const char* type,
                                       const sucs_ex_char_t* a, size_t an,
                                       const sucs_ex_char_t* b, size_t bn,
                                       int* result);

/* Build a caller-buffer sort key (`scratch` holds weights; no heap).
 * The key aliases `scratch` and must not outlive it. */
stdic_status_t stdic_collation_key(const char* locale, const char* type,
                                   const sucs_ex_char_t* text, size_t len,
                                   suts_suca_weight_t* scratch,
                                   size_t scratch_cap,
                                   suts_suca_key_t* key);

/* Case-insensitive equality shortcut: primary-strength equality under
 * the locale's collation (accent-insensitive too). False on error. */
bool stdic_collation_equal_primary(const char* locale, const char* type,
                                   const sucs_ex_char_t* a, size_t an,
                                   const sucs_ex_char_t* b, size_t bn);

/* Stable insertion sort of `items` (views are copied, text is not) by
 * locale collation. O(n^2) comparisons; intended for small arrays and
 * tests. For large inputs build sort keys with stdic_collation_key and
 * sort keys externally. */
stdic_status_t stdic_collation_sort(const char* locale, const char* type,
                                    stdic_ustring_t* items, size_t count);

#ifdef __cplusplus
}
#endif

#endif /* STDIC_STDIC_COLLATION_H */
