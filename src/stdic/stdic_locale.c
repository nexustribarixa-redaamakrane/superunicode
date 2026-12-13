/* SUStdIClib — locale services over SLDF Core/General/Supplemental.
 * See include/stdic/stdic_locale.h. */

#include "stdic/stdic_locale.h"
#include "stdic_internal.h"

#include "suts/suts_sldf_general.h"
#include "suts/suts_sldf_supplemental.h"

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

static bool copy_tag(const char* src, char* out, size_t cap)
{
    size_t i, n;
    if (!src || !out) return false;
    n = stdic__ascii_len(src);
    if (cap <= n) return false;
    for (i = 0; i <= n; i++) out[i] = src[i];
    return true;
}

bool stdic_locale_id_valid(const char* tag)
{
    return sldf_locale_id_valid(tag);
}

stdic_status_t stdic_locale_parse(const char* tag, stdic_locale_id_t* out)
{
    if (!out) return STDIC_ERR_INVALID_ARG;
    return map_sldf(sldf_locale_id_parse(tag, out));
}

stdic_status_t stdic_locale_format_id(const stdic_locale_id_t* id,
                                      char* out, size_t cap)
{
    if (!id || !out) return STDIC_ERR_INVALID_ARG;
    return map_sldf(sldf_locale_id_format(id, out, cap));
}

stdic_status_t stdic_locale_canonicalize(const char* tag,
                                         char* out, size_t cap)
{
    if (!tag || !out) return STDIC_ERR_INVALID_ARG;
    return map_sldf(sldf_locale_canonicalize(tag, out, cap));
}

size_t stdic_locale_count(void)
{
    return sldf_locale_registry_count();
}

bool stdic_locale_tag_at(size_t index, char* out, size_t cap)
{
    const sldf_locale_record_t* rec = sldf_locale_record_at(index);
    return rec ? copy_tag(rec->tag, out, cap) : false;
}

bool stdic_locale_is_available(const char* tag)
{
    return sldf_locale_lookup(tag) != NULL;
}

bool stdic_locale_best_match(const char* tag, char* out, size_t cap)
{
    const sldf_locale_record_t* rec = sldf_locale_best_match(tag);
    return rec ? copy_tag(rec->tag, out, cap) : false;
}

stdic_status_t stdic_locale_parent(const char* tag, char* out, size_t cap)
{
    if (!tag || !out) return STDIC_ERR_INVALID_ARG;
    return map_sldf(sldf_locale_parent_tag(tag, out, cap));
}

stdic_status_t stdic_locale_fallback_chain(
    const char* tag, char (*out)[STDIC_LOCALE_MAX_TAG], size_t cap,
    size_t* out_count)
{
    char current[STDIC_LOCALE_MAX_TAG];
    size_t count = 0u;
    stdic_status_t st;
    if (!tag) return STDIC_ERR_INVALID_ARG;
    st = stdic_locale_canonicalize(tag, current, sizeof(current));
    if (st != STDIC_OK) return st;
    for (;;) {
        bool is_root = stdic__ascii_ieq(current, "root");
        if (out && count < cap) {
            size_t i, n = stdic__ascii_len(current);
            if (n >= STDIC_LOCALE_MAX_TAG) return STDIC_ERR_BUFFER_TOO_SMALL;
            for (i = 0; i <= n; i++) out[count][i] = current[i];
        }
        count++;
        if (is_root) break;
        st = stdic_locale_parent(current, current, sizeof(current));
        if (st == STDIC_NOT_FOUND) break; /* defensive; root handled above */
        if (st != STDIC_OK) return st;
    }
    if (out_count) *out_count = count;
    if (!out || cap < count) return STDIC_ERR_BUFFER_TOO_SMALL;
    return STDIC_OK;
}

bool stdic_locale_is_ancestor(const char* ancestor, const char* descendant)
{
    return sldf_locale_is_ancestor(ancestor, descendant);
}

stdic_status_t stdic_locale_maximize(const char* tag, char* out, size_t cap)
{
    if (!tag || !out) return STDIC_ERR_INVALID_ARG;
    return map_sldf(sldf_supplemental_likely_subtags(tag, out, cap));
}

stdic_status_t stdic_locale_display_name(const char* display_locale,
                                         const char* target_locale,
                                         char* out, size_t cap)
{
    if (!display_locale || !target_locale || !out)
        return STDIC_ERR_INVALID_ARG;
    return map_sldf(sldf_general_format_locale(display_locale, target_locale,
                                               out, cap));
}

stdic_text_direction_t stdic_locale_text_direction(const char* locale)
{
    sldf_general_text_direction_t d = sldf_general_text_direction(locale);
    return d == SUTS_SLDF_GENERAL_TEXT_RTL ? STDIC_TEXT_DIRECTION_RTL
                                           : STDIC_TEXT_DIRECTION_LTR;
}

/* ── Locale identification ──────────────────────────────────────────── */

static bool copy_field(const char* src, char* out, size_t cap)
{
    size_t n, i;
    if (!src || !out || cap == 0) return false;
    n = stdic__ascii_len(src);
    if (n == 0 || cap <= n) return false;
    for (i = 0; i <= n; i++) out[i] = src[i];
    return true;
}

bool stdic_locale_language(const stdic_locale_id_t* id, char* out, size_t cap)
{
    if (!id || !out) return false;
    return copy_tag(id->language, out, cap);
}

bool stdic_locale_script(const stdic_locale_id_t* id, char* out, size_t cap)
{
    if (!id || !out) return false;
    if (id->script[0] == '\0') return false;
    return copy_tag(id->script, out, cap);
}

bool stdic_locale_territory(const stdic_locale_id_t* id, char* out, size_t cap)
{
    if (!id || !out) return false;
    if (id->territory[0] == '\0') return false;
    return copy_tag(id->territory, out, cap);
}

/* ── Minimize ───────────────────────────────────────────────────────── */
/* Inverse of maximize: try dropping script and/or territory when they
 * match likely-subtag data. Uses sldf_supplemental_likely_subtag_exact
 * to check whether a candidate minimal tag's likely-subtag result equals
 * the original tag. */
stdic_status_t stdic_locale_minimize(const char* tag, char* out, size_t cap)
{
    char canonical[STDIC_LOCALE_MAX_TAG];
    stdic_locale_id_t id;
    char candidate[STDIC_LOCALE_MAX_TAG];
    const sldf_likely_subtag_t* ls;
    size_t n;

    if (!tag || !out) return STDIC_ERR_INVALID_ARG;

    /* Canonicalize first. */
    if (stdic_locale_canonicalize(tag, canonical, sizeof(canonical)) != STDIC_OK)
        return STDIC_ERR_INVALID_ARG;
    if (stdic_locale_parse(canonical, &id) != STDIC_OK)
        return STDIC_ERR_INVALID_ARG;

    /* Already minimal: root or language-only with no script/territory. */
    if (id.is_root) {
        if (cap <= stdic__ascii_len(canonical)) return STDIC_ERR_BUFFER_TOO_SMALL;
        copy_tag(canonical, out, cap);
        return STDIC_OK;
    }

    /* Try language-only (drop script and territory). */
    n = stdic__ascii_len(id.language);
    if (n > 0 && cap > n) {
        for (n = 0; n < stdic__ascii_len(id.language); n++)
            candidate[n] = id.language[n];
        candidate[n] = '\0';
        ls = sldf_supplemental_likely_subtag_exact(candidate);
        if (ls && stdic__ascii_ieq(ls->to, canonical)) {
            copy_tag(candidate, out, cap);
            return STDIC_OK;
        }
    }

    /* Try language + script (drop territory). */
    if (id.script[0] != '\0') {
        size_t k = 0;
        for (n = 0; id.language[n] != '\0'; n++) candidate[k++] = id.language[n];
        candidate[k++] = '-';
        for (n = 0; id.script[n] != '\0'; n++) candidate[k++] = id.script[n];
        candidate[k] = '\0';
        ls = sldf_supplemental_likely_subtag_exact(candidate);
        if (ls && stdic__ascii_ieq(ls->to, canonical)) {
            if (cap <= k) return STDIC_ERR_BUFFER_TOO_SMALL;
            for (n = 0; n <= k; n++) out[n] = candidate[n];
            return STDIC_OK;
        }
    }

    /* No minimization possible. */
    return STDIC_NOT_FOUND;
}
