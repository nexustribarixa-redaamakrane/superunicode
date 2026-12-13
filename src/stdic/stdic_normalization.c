/* SUStdIClib — normalization via SUCF (SUAS-004). NFC, NFD, NFKC, NFKD. */

#include "stdic/stdic_normalization.h"

#include "suas/suas_sucf.h"

static stdic_status_t map_sucf(suas_sucf_status_t st)
{
    switch (st) {
    case SUAS_SUCF_OK:                  return STDIC_OK;
    case SUAS_SUCF_ERR_BUFFER_TOO_SMALL:
    case SUAS_SUCF_ERR_OVERFLOW:        return STDIC_ERR_BUFFER_TOO_SMALL;
    default:                            return STDIC_ERR_INVALID_ARG;
    }
}

stdic_status_t stdic_normalize(stdic_normalization_form_t form,
                               const sucs_ex_char_t* in, size_t n,
                               sucs_ex_char_t* out, size_t cap,
                               size_t* out_len)
{
    suas_sucf_options_t o;
    suas_sucf_form_t f;
    size_t written = 0u;
    suas_sucf_status_t st;

    if (form != STDIC_NORM_NFC && form != STDIC_NORM_NFD &&
        form != STDIC_NORM_NFKC && form != STDIC_NORM_NFKD)
        return STDIC_ERR_INVALID_ARG;
    if ((n > 0u && (!in || !out))) return STDIC_ERR_INVALID_ARG;
    if (n == 0u) { if (out_len) *out_len = 0u; return STDIC_OK; }

    /* Map stdic forms to SUCF forms: NFC->C, NFD->D, NFKC->KC, NFKD->KD.
     * The stdic enum is NFC=0,NFD=1,NFKC=2,NFKD=3 while SUCF is D=0,C=1,KD=2,KC=3. */
    f = (suas_sucf_form_t)(form ^ 1u); /* swap low bit: 0<->1, 2<->3 */
    suas_sucf_options_default(&o);
    st = suas_sucf_transform(in, n, f, &o, out, cap, &written);
    if (st == SUAS_SUCF_OK && out_len) *out_len = written;
    return map_sucf(st);
}

bool stdic_is_normalized(stdic_normalization_form_t form,
                         const sucs_ex_char_t* in, size_t n)
{
    suas_sucf_options_t o;
    suas_sucf_form_t f;
    if (form != STDIC_NORM_NFC && form != STDIC_NORM_NFD &&
        form != STDIC_NORM_NFKC && form != STDIC_NORM_NFKD)
        return false;
    if (n > 0u && !in) return false;
    f = (suas_sucf_form_t)(form ^ 1u); /* swap low bit: 0<->1, 2<->3 */
    suas_sucf_options_default(&o);
    return suas_sucf_quick_check(in, n, f, &o) == SUAS_SUCF_QC_YES;
}

bool stdic_string_canonical_equal(const sucs_ex_char_t* a, size_t an,
                                  const sucs_ex_char_t* b, size_t bn,
                                  sucs_ex_char_t* scratch_a, size_t capa,
                                  sucs_ex_char_t* scratch_b, size_t capb)
{
    size_t na = 0u, nb = 0u, i;
    if (stdic_normalize(STDIC_NORM_NFC, a, an, scratch_a, capa, &na) != STDIC_OK)
        return false;
    if (stdic_normalize(STDIC_NORM_NFC, b, bn, scratch_b, capb, &nb) != STDIC_OK)
        return false;
    if (na != nb) return false;
    for (i = 0; i < na; i++) if (scratch_a[i] != scratch_b[i]) return false;
    return true;
}
