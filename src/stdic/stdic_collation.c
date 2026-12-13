/* SUStdIClib — collation over SLDF collation settings + SUCA ordering. */

#include "stdic/stdic_collation.h"

#include "suts/suts_sldf_collation.h"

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

static const char* type_or_standard(const char* type)
{
    return type ? type : "standard";
}

stdic_status_t stdic_collation_options(const char* locale, const char* type,
                                       stdic_collation_options_t* out)
{
    if (!locale || !out) return STDIC_ERR_INVALID_ARG;
    return map_sldf(sldf_collation_options(locale, type_or_standard(type),
                                           &out->suca, &out->numeric));
}

stdic_status_t stdic_collation_compare(const char* locale, const char* type,
                                       const sucs_ex_char_t* a, size_t an,
                                       const sucs_ex_char_t* b, size_t bn,
                                       int* result)
{
    if (!locale || !result) return STDIC_ERR_INVALID_ARG;
    if ((an > 0u && !a) || (bn > 0u && !b)) return STDIC_ERR_INVALID_ARG;
    return map_sldf(sldf_collation_compare(locale, type_or_standard(type),
                                           a, an, b, bn, result));
}

stdic_status_t stdic_collation_key(const char* locale, const char* type,
                                   const sucs_ex_char_t* text, size_t len,
                                   suts_suca_weight_t* scratch,
                                   size_t scratch_cap,
                                   suts_suca_key_t* key)
{
    if (!locale || !key || !scratch) return STDIC_ERR_INVALID_ARG;
    if (len > 0u && !text) return STDIC_ERR_INVALID_ARG;
    return map_sldf(sldf_collation_key(locale, type_or_standard(type),
                                       text, len, scratch, scratch_cap, key));
}

bool stdic_collation_equal_primary(const char* locale, const char* type,
                                   const sucs_ex_char_t* a, size_t an,
                                   const sucs_ex_char_t* b, size_t bn)
{
    stdic_collation_options_t o;
    int r = 1;
    stdic_collation_strength_t saved;
    if (!locale || (an > 0u && !a) || (bn > 0u && !b)) return false;
    if (stdic_collation_options(locale, type, &o) != STDIC_OK) return false;
    saved = (stdic_collation_strength_t)o.suca.strength;
    (void)saved;
    o.suca.strength = SUTS_SUCA_STRENGTH_PRIMARY;
    if (suts_suca_compare(a, an, b, bn, &o.suca, &r) != SUTS_SUCA_OK)
        return false;
    return r == 0;
}

stdic_status_t stdic_collation_sort(const char* locale, const char* type,
                                    stdic_ustring_t* items, size_t count)
{
    size_t i, j;
    if (!locale || (count > 0u && !items)) return STDIC_ERR_INVALID_ARG;
    for (i = 1u; i < count; i++) {
        stdic_ustring_t key = items[i];
        j = i;
        while (j > 0u) {
            int r = 0;
            stdic_status_t st = stdic_collation_compare(
                locale, type, items[j - 1u].data, items[j - 1u].length,
                key.data, key.length, &r);
            if (st != STDIC_OK) return st;
            if (r <= 0) break;
            items[j] = items[j - 1u];
            j--;
        }
        items[j] = key;
    }
    return STDIC_OK;
}
