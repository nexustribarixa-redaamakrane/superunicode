/* SUStdIClib — library identity. See include/stdic/stdic_types.h. */

#include "stdic/stdic_types.h"
#include "stdic_internal.h"

const char* stdic_version_string(void)
{
    return STDIC_VERSION_STRING;
}

const char* stdic_superunicode_version_string(void)
{
    return STDIC_SUPERUNICODE_VERSION_STRING;
}

const char* stdic_status_name(stdic_status_t status)
{
    switch (status) {
    case STDIC_OK:                   return "STDIC_OK";
    case STDIC_NOT_FOUND:            return "STDIC_NOT_FOUND";
    case STDIC_ERR_INVALID_ARG:      return "STDIC_ERR_INVALID_ARG";
    case STDIC_ERR_BUFFER_TOO_SMALL: return "STDIC_ERR_BUFFER_TOO_SMALL";
    case STDIC_ERR_BAD_TAG:          return "STDIC_ERR_BAD_TAG";
    case STDIC_ERR_UNSUPPORTED:      return "STDIC_ERR_UNSUPPORTED";
    case STDIC_ERR_INVALID_DATA:     return "STDIC_ERR_INVALID_DATA";
    case STDIC_ERR_PARSE:            return "STDIC_ERR_PARSE";
    default:                         return "STDIC_ERR_UNKNOWN";
    }
}

bool stdic_locale_is_turkic(const char* locale)
{
    return stdic__locale_is_turkic(locale);
}
