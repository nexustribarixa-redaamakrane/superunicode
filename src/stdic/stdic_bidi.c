/* SUStdIClib — bidi resolution over SDF (SUAS-001). See stdic_bidi.h
 * for the 31-bit domain contract and the run-scratch requirement. */

#include "stdic/stdic_bidi.h"

#define BASE_MAX_U32 0x7FFFFFFFUL

stdic_status_t stdic_bidi_classify(sucs_ex_char_t cp,
                                   stdic_bidi_class_t* out_cls)
{
    if (!out_cls || cp > (sucs_ex_char_t)BASE_MAX_U32)
        return STDIC_ERR_INVALID_ARG;
    *out_cls = suas_sdf_bidi_classify((uint32_t)cp);
    return STDIC_OK;
}

stdic_status_t stdic_bidi_mirror_pair(sucs_ex_char_t cp,
                                      sucs_ex_char_t* paired, bool* mirrored)
{
    uint32_t p = 0u;
    int m = 0;
    if (!paired || !mirrored || cp > (sucs_ex_char_t)BASE_MAX_U32)
        return STDIC_ERR_INVALID_ARG;
    suas_sdf_bidi_mirror((uint32_t)cp, &p, &m);
    *paired = (sucs_ex_char_t)p;
    *mirrored = (m != 0);
    return STDIC_OK;
}

stdic_status_t stdic_bidi_resolve(const sucs_ex_char_t* text, size_t len,
                                  stdic_bidi_para_dir_t para_dir,
                                  uint32_t* scratch32,
                                  suas_sdf_run_t* run_scratch,
                                  stdic_bidi_run_t* out,
                                  int* visual,
                                  uint8_t* out_para_level)
{
    suas_sdf_para_dir_t pd;
    suas_sdf_bidi_status_t st;
    uint8_t level = 0u;
    size_t i;
    if (len > 0u && (!text || !scratch32 || !run_scratch || !out))
        return STDIC_ERR_INVALID_ARG;
    if (para_dir == STDIC_BIDI_LTR) pd = SUAS_SDF_PARA_LTR;
    else if (para_dir == STDIC_BIDI_RTL) pd = SUAS_SDF_PARA_RTL;
    else if (para_dir == STDIC_BIDI_AUTO) pd = SUAS_SDF_PARA_AUTO;
    else return STDIC_ERR_INVALID_ARG;
    for (i = 0; i < len; i++) {
        if (text[i] > (sucs_ex_char_t)BASE_MAX_U32) return STDIC_ERR_INVALID_ARG;
        scratch32[i] = (uint32_t)text[i];
    }
    st = suas_sdf_resolve_paragraph(scratch32, len, pd, run_scratch, visual,
                                    &level);
    if (st != SUAS_SDF_BIDI_OK) return STDIC_ERR_INVALID_ARG;
    for (i = 0; i < len; i++) {
        out[i].cp = (sucs_ex_char_t)run_scratch[i].cp;
        out[i].cls = run_scratch[i].cls;
        out[i].level = run_scratch[i].level;
        out[i].mirrored = (run_scratch[i].mirrored != 0);
        out[i].removed = (run_scratch[i].removed != 0);
    }
    if (out_para_level) *out_para_level = level;
    return STDIC_OK;
}

bool stdic_bidi_paragraph_level(const sucs_ex_char_t* text, size_t len,
                                uint32_t* scratch32,
                                suas_sdf_run_t* run_scratch,
                                stdic_bidi_run_t* out,
                                uint8_t* out_level)
{
    if (!out_level) return false;
    return stdic_bidi_resolve(text, len, STDIC_BIDI_AUTO, scratch32,
                              run_scratch, out, NULL, out_level) == STDIC_OK;
}
