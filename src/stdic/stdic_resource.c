/* SUStdIClib — resources over SLDF MessageFormat (SUTS-003 Phase 9). */

#include "stdic/stdic_resource.h"

static stdic_status_t map_sldf(suts_sldf_status_t st)
{
    switch (st) {
    case SUTS_SLDF_OK:                return STDIC_OK;
    case SUTS_SLDF_NOT_FOUND:         return STDIC_NOT_FOUND;
    case SUTS_SLDF_ERR_BAD_TAG:       return STDIC_ERR_BAD_TAG;
    case SUTS_SLDF_ERR_OVERFLOW:      return STDIC_ERR_BUFFER_TOO_SMALL;
    case SUTS_SLDF_ERR_INVALID_DATA:  return STDIC_ERR_INVALID_DATA;
    default:                          return STDIC_ERR_INVALID_ARG;
    }
}

bool stdic_resource_available(const char* locale, const char* id)
{
    if (!locale || !id) return false;
    return sldf_messageformat_record(locale, id) != NULL;
}

stdic_status_t stdic_resource_format(const char* locale, const char* id,
                                     const stdic_resource_arg_t* args,
                                     size_t arg_count,
                                     sucs_ex_char_t* out, size_t cap,
                                     size_t* out_len)
{
    if (!out_len) return STDIC_ERR_INVALID_ARG;
    return map_sldf(sldf_messageformat_format(locale, id, args, arg_count,
                                              out, cap, out_len));
}

size_t stdic_resource_count(void)
{
    return sldf_messageformat_registry_count();
}

stdic_status_t stdic_resource_validate(void)
{
    return map_sldf(sldf_messageformat_registry_validate());
}
