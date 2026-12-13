#ifndef STDIC_STDIC_RESOURCE_H
#define STDIC_STDIC_RESOURCE_H

/* SUStdIClib — localized resource (message) lookup over SLDF
 * MessageFormat (SUTS-003 Phase 9), the ecosystem's compiled resource
 * registry.
 *
 * There is no runtime resource-bundle file format in 0.1.0: messages
 * are compiled into the SLDF registry offline (sldf-xmlc), and lookup
 * walks the locale inheritance chain to root (SLDF semantics; an
 * unregistered-but-valid tag still resolves root messages). Message
 * patterns are SLDF-owned byte strings internally, but formatting
 * output here is codepoints, like every other stdic text result.
 */

#include <stdbool.h>
#include <stddef.h>

#include "stdic/stdic_types.h"
#include "suts/suts_sldf_messageformat.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Format arguments. Alias of the SLDF MessageFormat argument type. */
typedef sldf_messageformat_arg_t stdic_resource_arg_t;

/* True when `id` resolves for `locale` through the inheritance chain. */
bool stdic_resource_available(const char* locale, const char* id);

/* Format message `id` for `locale` with named arguments.
 * Output is codepoints; no NUL terminator is appended (cap counts
 * codepoints only; *out_len is required by SLDF and must be non-NULL
 * semantics are inherited: pass a valid pointer). Unchanged on error.
 * Unknown id is STDIC_NOT_FOUND; malformed locale/id is
 * STDIC_ERR_BAD_TAG / STDIC_ERR_INVALID_ARG per SLDF. */
stdic_status_t stdic_resource_format(const char* locale, const char* id,
                                     const stdic_resource_arg_t* args,
                                     size_t arg_count,
                                     sucs_ex_char_t* out, size_t cap,
                                     size_t* out_len);

/* Number of compiled message records (all locales). */
size_t stdic_resource_count(void);

/* Registry consistency check wrapper: STDIC_OK when SLDF validates. */
stdic_status_t stdic_resource_validate(void);

#ifdef __cplusplus
}
#endif

#endif /* STDIC_STDIC_RESOURCE_H */
