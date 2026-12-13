/* SUTS-003 — System Locale Data & Formatting (SLDF)
 *
 * Phase 2 — General locale data: display names, layout, exemplars,
 * delimiters, list patterns, measurement units, annotations, and context
 * transforms.
 *
 * Reference implementation of the General portion of
 * docs/suts/SUTS-003-sldf.md. The immutable record table and FNV-1a index are
 * produced offline by tools/sldf_xmlc.c from the XML datasets in
 * data/sldf/general and compiled in through
 * src/suts/generated/suts_sldf_general_data.c. This translation unit is
 * freestanding C99 and performs no allocation, no XML parsing, and no file
 * access.
 *
 * General records are keyed by Phase 1 Core tags. Every effective lookup walks
 * the Core parent chain, so a sparse regional record inherits unresolved
 * facets from its language record and finally from root.
 */

#include "suts/suts_sldf_general.h"
#include "suts/suts_sldf_core.h"
#include "generated/suts_sldf_general_data.h"
#include "suas/suas_sts.h"

#define SLDF_GENERAL_INDEX_EMPTY ((uint16_t)0xFFFFu)
#define SLDF_GENERAL_TAG_BUF     (SUTS_SLDF_CORE_MAX_TAG_LEN + 1u)

/* ── Small freestanding string helpers ─────────────────────────────── */

static int gen_streq(const char* a, const char* b)
{
    size_t i = 0u;
    if (!a || !b)
        return 0;
    while (a[i] && b[i]) {
        if (a[i] != b[i])
            return 0;
        i++;
    }
    return a[i] == b[i];
}

static int gen_strcmp(const char* a, const char* b)
{
    size_t i = 0u;
    if (!a || !b)
        return a ? 1 : (b ? -1 : 0);
    while (a[i] && b[i] && a[i] == b[i])
        i++;
    return (int)(unsigned char)a[i] - (int)(unsigned char)b[i];
}

static size_t gen_strlen(const char* s)
{
    size_t n = 0u;
    if (!s)
        return 0u;
    while (s[n])
        n++;
    return n;
}

static int gen_copy(char* out, size_t cap, const char* s)
{
    size_t i = 0u;
    if (!out || cap == 0u)
        return 0;
    if (!s)
        s = "";
    while (s[i]) {
        if (i + 1u >= cap)
            return 0;
        out[i] = s[i];
        i++;
    }
    out[i] = '\0';
    return 1;
}

static int gen_append(char* out, size_t cap, size_t* pos, const char* s)
{
    if (!out || !pos || cap == 0u)
        return 0;
    if (!s)
        s = "";
    while (*s) {
        if (*pos + 1u >= cap)
            return 0;
        out[(*pos)++] = *s++;
    }
    out[*pos] = '\0';
    return 1;
}

static int gen_append_char(char* out, size_t cap, size_t* pos, char c)
{
    if (!out || !pos || cap == 0u)
        return 0;
    if (*pos + 1u >= cap)
        return 0;
    out[(*pos)++] = c;
    out[*pos] = '\0';
    return 1;
}

static int gen_contains(const char* s, const char* needle)
{
    size_t i;
    size_t nlen = gen_strlen(needle);
    if (!s)
        return 0;
    if (nlen == 0u)
        return 1;
    for (i = 0u; s[i]; i++) {
        size_t k;
        for (k = 0u; k < nlen; k++) {
            if (!s[i + k] || s[i + k] != needle[k])
                break;
        }
        if (k == nlen)
            return 1;
    }
    return 0;
}

static int gen_pattern2_valid(const char* pattern)
{
    return pattern && gen_contains(pattern, "{0}") &&
           gen_contains(pattern, "{1}");
}

/* ── Generated index probe ─────────────────────────────────────────── */

static uint32_t gen_hash(const char* s)
{
    uint32_t h = SUTS_SLDF_FNV_OFFSET_BASIS;
    while (s && *s) {
        h ^= (uint8_t)*s++;
        h *= SUTS_SLDF_FNV_PRIME;
    }
    return h;
}

static const sldf_general_record_t* gen_probe(const char* canonical_tag)
{
    const sldf_general_generated_t* g = &suts_sldf_general_generated;
    uint32_t mask;
    uint32_t h;
    uint32_t start;

    if (!canonical_tag || !g->records || !g->index || g->index_size == 0u)
        return NULL;
    if ((g->index_size & (g->index_size - 1u)) != 0u)
        return NULL;

    mask = (uint32_t)(g->index_size - 1u);
    h = gen_hash(canonical_tag) & mask;
    start = h;
    for (;;) {
        uint16_t v = g->index[h];
        if (v == SLDF_GENERAL_INDEX_EMPTY)
            return NULL;
        if ((size_t)v < g->record_count &&
            gen_streq(g->records[v].tag, canonical_tag))
            return &g->records[v];
        h = (h + 1u) & mask;
        if (h == start)
            return NULL;
    }
}

static const sldf_locale_record_t* gen_core_anchor(const char* locale)
{
    const sldf_locale_record_t* core;
    sldf_locale_id_t id;
    char buf[SLDF_GENERAL_TAG_BUF];

    if (!locale)
        return NULL;

    core = sldf_locale_lookup(locale);
    if (core)
        return core;

    /* An unregistered but structurally valid locale still inherits through
     * its truncation parents: de-AT -> de -> root. */
    if (sldf_locale_id_parse(locale, &id) != SUTS_SLDF_OK)
        return NULL;
    while (!id.is_root) {
        if (id.variant_count > 0u) {
            id.variant_count--;
            id.variants[id.variant_count][0] = '\0';
        } else if (id.territory[0]) {
            id.territory[0] = '\0';
        } else if (id.script[0]) {
            id.script[0] = '\0';
        } else {
            id.language[0] = '\0';
            id.is_root = 1u;
        }
        if (sldf_locale_id_format(&id, buf, sizeof(buf)) != SUTS_SLDF_OK)
            return NULL;
        core = sldf_locale_lookup(buf);
        if (core)
            return core;
    }
    return sldf_locale_lookup("root");
}

/* ── Metadata ──────────────────────────────────────────────────────── */

const char* sldf_general_version_string(void)
{
    return "1.0.0";
}

const char* sldf_general_data_version(void)
{
    return suts_sldf_general_generated.data_version;
}

const char* sldf_general_schema_version(void)
{
    return suts_sldf_general_generated.schema_version;
}

/* ── Registry enumeration and exact lookup ─────────────────────────── */

size_t sldf_general_registry_count(void)
{
    return suts_sldf_general_generated.record_count;
}

const sldf_general_record_t* sldf_general_record_at(size_t index)
{
    if (index >= suts_sldf_general_generated.record_count ||
        !suts_sldf_general_generated.records)
        return NULL;
    return &suts_sldf_general_generated.records[index];
}

const sldf_general_record_t* sldf_general_record(const char* tag)
{
    const sldf_locale_record_t* core = sldf_locale_lookup(tag);
    if (!core || !core->tag)
        return NULL;
    return gen_probe(core->tag);
}

/* ── Per-facet inheritance walkers ─────────────────────────────────── */

typedef int (*gen_record_pred_t)(const sldf_general_record_t* rec,
                                 const void* ctx);

static const sldf_general_record_t* gen_first_facet(
    const char* locale, gen_record_pred_t pred, const void* ctx)
{
    const sldf_locale_record_t* core = gen_core_anchor(locale);
    while (core) {
        const sldf_general_record_t* rec = gen_probe(core->tag);
        if (rec && pred(rec, ctx))
            return rec;
        core = sldf_locale_parent_record(core);
    }
    return NULL;
}

static int pred_locale_pattern(const sldf_general_record_t* r, const void* c)
{
    (void)c;
    return r->locale_pattern != NULL;
}

static int pred_script_pattern(const sldf_general_record_t* r, const void* c)
{
    (void)c;
    return r->script_pattern != NULL;
}

static int pred_territory_pattern(const sldf_general_record_t* r, const void* c)
{
    (void)c;
    return r->territory_pattern != NULL;
}

static int pred_variant_pattern(const sldf_general_record_t* r, const void* c)
{
    (void)c;
    return r->variant_pattern != NULL;
}

static int pred_direction(const sldf_general_record_t* r, const void* c)
{
    (void)c;
    return r->has_direction != 0u;
}

static int pred_orientation(const sldf_general_record_t* r, const void* c)
{
    (void)c;
    return r->has_orientation != 0u;
}

static int pred_measurement(const sldf_general_record_t* r, const void* c)
{
    (void)c;
    return r->has_measurement != 0u;
}

static int pred_delimiters(const sldf_general_record_t* r, const void* c)
{
    (void)c;
    return r->delimiters != NULL;
}

static int pred_list(const sldf_general_record_t* r, const void* c)
{
    (void)c;
    return r->list_patterns != NULL;
}

typedef struct {
    int type;
} exemplar_ctx_t;

static int pred_exemplar(const sldf_general_record_t* r, const void* c)
{
    const exemplar_ctx_t* ctx = (const exemplar_ctx_t*)c;
    size_t i;
    for (i = 0u; i < r->exemplar_count; i++) {
        if (r->exemplars && r->exemplars[i].type == (uint8_t)ctx->type)
            return 1;
    }
    return 0;
}

typedef struct {
    int context;
} context_ctx_t;

static int pred_context(const sldf_general_record_t* r, const void* c)
{
    const context_ctx_t* ctx = (const context_ctx_t*)c;
    return (r->context_set & (uint8_t)(1u << (unsigned)ctx->context)) != 0u;
}

/* ── Display names ─────────────────────────────────────────────────── */

static const sldf_general_name_t* gen_name_array(
    const sldf_general_record_t* rec, sldf_general_name_kind_t kind,
    size_t* count)
{
    switch (kind) {
    case SUTS_SLDF_GENERAL_NAME_LANGUAGE:
        *count = rec->language_count;
        return rec->languages;
    case SUTS_SLDF_GENERAL_NAME_SCRIPT:
        *count = rec->script_count;
        return rec->scripts;
    case SUTS_SLDF_GENERAL_NAME_TERRITORY:
        *count = rec->territory_count;
        return rec->territories;
    case SUTS_SLDF_GENERAL_NAME_VARIANT:
        *count = rec->variant_count;
        return rec->variants;
    default:
        *count = 0u;
        return NULL;
    }
}

static const sldf_general_name_t* gen_find_name(
    const sldf_general_record_t* rec, sldf_general_name_kind_t kind,
    const char* code)
{
    size_t n = 0u;
    size_t lo = 0u;
    size_t hi;
    const sldf_general_name_t* arr;

    if (!rec || !code)
        return NULL;
    arr = gen_name_array(rec, kind, &n);
    if (!arr)
        return NULL;
    hi = n;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2u;
        int c = gen_strcmp(arr[mid].code, code);
        if (c == 0)
            return &arr[mid];
        if (c < 0)
            lo = mid + 1u;
        else
            hi = mid;
    }
    return NULL;
}

const sldf_general_name_t* sldf_general_name_entry(
    const char* locale, sldf_general_name_kind_t kind, const char* code)
{
    const sldf_locale_record_t* core;
    const sldf_general_name_t* found;

    if (!code || (unsigned)kind >= SUTS_SLDF_GENERAL_NAME_KIND_COUNT)
        return NULL;
    core = gen_core_anchor(locale);
    while (core) {
        found = gen_find_name(gen_probe(core->tag), kind, code);
        if (found)
            return found;
        core = sldf_locale_parent_record(core);
    }
    return NULL;
}

const char* sldf_general_display_name(
    const char* locale, sldf_general_name_kind_t kind, const char* code)
{
    const sldf_general_name_t* entry =
        sldf_general_name_entry(locale, kind, code);
    return entry ? entry->name : NULL;
}

const char* sldf_general_locale_pattern(const char* locale)
{
    const sldf_general_record_t* r =
        gen_first_facet(locale, pred_locale_pattern, NULL);
    return r ? r->locale_pattern : NULL;
}

const char* sldf_general_script_pattern(const char* locale)
{
    const sldf_general_record_t* r =
        gen_first_facet(locale, pred_script_pattern, NULL);
    return r ? r->script_pattern : NULL;
}

const char* sldf_general_territory_pattern(const char* locale)
{
    const sldf_general_record_t* r =
        gen_first_facet(locale, pred_territory_pattern, NULL);
    return r ? r->territory_pattern : NULL;
}

const char* sldf_general_variant_pattern(const char* locale)
{
    const sldf_general_record_t* r =
        gen_first_facet(locale, pred_variant_pattern, NULL);
    return r ? r->variant_pattern : NULL;
}

/* ── Layout, measurement, and context ──────────────────────────────── */

sldf_general_text_direction_t sldf_general_text_direction(const char* locale)
{
    const sldf_general_record_t* r =
        gen_first_facet(locale, pred_direction, NULL);
    if (!r || r->direction != SUTS_SLDF_GENERAL_TEXT_RTL)
        return SUTS_SLDF_GENERAL_TEXT_LTR;
    return SUTS_SLDF_GENERAL_TEXT_RTL;
}

sldf_general_line_orientation_t sldf_general_line_orientation(const char* locale)
{
    const sldf_general_record_t* r =
        gen_first_facet(locale, pred_orientation, NULL);
    if (!r || r->orientation != SUTS_SLDF_GENERAL_ORIENT_VERTICAL)
        return SUTS_SLDF_GENERAL_ORIENT_HORIZONTAL;
    return SUTS_SLDF_GENERAL_ORIENT_VERTICAL;
}

sldf_general_measurement_system_t sldf_general_measurement_system(
    const char* locale)
{
    const sldf_general_record_t* r =
        gen_first_facet(locale, pred_measurement, NULL);
    if (!r)
        return SUTS_SLDF_GENERAL_MEASUREMENT_METRIC;
    if (r->measurement == SUTS_SLDF_GENERAL_MEASUREMENT_US)
        return SUTS_SLDF_GENERAL_MEASUREMENT_US;
    if (r->measurement == SUTS_SLDF_GENERAL_MEASUREMENT_UK)
        return SUTS_SLDF_GENERAL_MEASUREMENT_UK;
    return SUTS_SLDF_GENERAL_MEASUREMENT_METRIC;
}

sldf_general_context_transform_t sldf_general_context_transform(
    const char* locale, sldf_general_context_t context)
{
    const sldf_general_record_t* r;
    context_ctx_t ctx;

    if ((unsigned)context >= SUTS_SLDF_GENERAL_CONTEXT_COUNT)
        return SUTS_SLDF_GENERAL_TRANSFORM_NONE;
    ctx.context = (int)context;
    r = gen_first_facet(locale, pred_context, &ctx);
    if (!r)
        return SUTS_SLDF_GENERAL_TRANSFORM_NONE;
    if (context == SUTS_SLDF_GENERAL_CONTEXT_UI_LIST_OR_MENU) {
        if (r->context_ui_list_or_menu <= SUTS_SLDF_GENERAL_TRANSFORM_LOWERCASE)
            return (sldf_general_context_transform_t)r->context_ui_list_or_menu;
    } else {
        if (r->context_stand_alone <= SUTS_SLDF_GENERAL_TRANSFORM_LOWERCASE)
            return (sldf_general_context_transform_t)r->context_stand_alone;
    }
    return SUTS_SLDF_GENERAL_TRANSFORM_NONE;
}

suts_sldf_status_t sldf_general_apply_context_transform(
    const char* locale, sldf_general_context_t context,
    const char* in, char* out, size_t cap)
{
    sldf_general_context_transform_t tr;
    char canon[SLDF_GENERAL_TAG_BUF];
    size_t len, i;
    int in_word = 0;
    if (!locale || !in || !out)
        return SUTS_SLDF_ERR_INVALID_ARG;
    if ((unsigned)context >= SUTS_SLDF_GENERAL_CONTEXT_COUNT)
        return SUTS_SLDF_ERR_INVALID_ARG;
    if (cap == 0u)
        return SUTS_SLDF_ERR_OVERFLOW;
    if (sldf_locale_canonicalize(locale, canon, sizeof(canon)) != SUTS_SLDF_OK)
        return SUTS_SLDF_ERR_BAD_TAG;
    if (!gen_core_anchor(canon))
        return SUTS_SLDF_NOT_FOUND;
    len = 0u;
    while (in[len])
        len++;
    if (len + 1u > cap)
        return SUTS_SLDF_ERR_OVERFLOW;
    tr = sldf_general_context_transform(locale, context);
    for (i = 0u; i < len; i++) {
        unsigned char c = (unsigned char)in[i];
        int alpha = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
        if (tr == SUTS_SLDF_GENERAL_TRANSFORM_UPPERCASE &&
            c >= 'a' && c <= 'z')
            c = (unsigned char)(c - 'a' + 'A');
        else if (tr == SUTS_SLDF_GENERAL_TRANSFORM_LOWERCASE &&
                 c >= 'A' && c <= 'Z')
            c = (unsigned char)(c - 'A' + 'a');
        else if (tr == SUTS_SLDF_GENERAL_TRANSFORM_TITLECASE && alpha) {
            if (!in_word) {
                if (c >= 'a' && c <= 'z')
                    c = (unsigned char)(c - 'a' + 'A');
            } else if (c >= 'A' && c <= 'Z') {
                c = (unsigned char)(c - 'A' + 'a');
            }
        }
        in_word = alpha ? 1 : 0;
        out[i] = (char)c;
    }
    out[len] = '\0';
    return SUTS_SLDF_OK;
}

/* ── Exemplars ─────────────────────────────────────────────────────── */

const sldf_general_exemplar_t* sldf_general_exemplar(
    const char* locale, sldf_general_exemplar_type_t type)
{
    const sldf_general_record_t* r;
    exemplar_ctx_t ctx;
    size_t i;

    if ((unsigned)type >= SUTS_SLDF_GENERAL_EXEMPLAR_TYPE_COUNT)
        return NULL;
    ctx.type = (int)type;
    r = gen_first_facet(locale, pred_exemplar, &ctx);
    if (!r)
        return NULL;
    for (i = 0u; i < r->exemplar_count; i++) {
        if (r->exemplars && r->exemplars[i].type == (uint8_t)type)
            return &r->exemplars[i];
    }
    return NULL;
}

bool sldf_general_exemplar_contains(
    const char* locale, sldf_general_exemplar_type_t type,
    sucs_ex_char_t codepoint)
{
    const sldf_general_exemplar_t* ex =
        sldf_general_exemplar(locale, type);
    size_t lo = 0u;
    size_t hi;

    if (!ex || !ex->codepoints)
        return false;
    hi = ex->count;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2u;
        if (ex->codepoints[mid] == codepoint)
            return true;
        if (ex->codepoints[mid] < codepoint)
            lo = mid + 1u;
        else
            hi = mid;
    }
    return false;
}

/* ── Delimiters, list patterns, units, annotations ─────────────────── */

const sldf_general_delimiters_t* sldf_general_delimiters(const char* locale)
{
    const sldf_general_record_t* r =
        gen_first_facet(locale, pred_delimiters, NULL);
    return r ? r->delimiters : NULL;
}

const sldf_general_list_patterns_t* sldf_general_list_patterns(
    const char* locale)
{
    const sldf_general_record_t* r =
        gen_first_facet(locale, pred_list, NULL);
    return r ? r->list_patterns : NULL;
}

const sldf_general_unit_t* sldf_general_unit(const char* locale,
                                             const char* code)
{
    const sldf_locale_record_t* core;
    size_t i;

    if (!code)
        return NULL;
    core = gen_core_anchor(locale);
    while (core) {
        const sldf_general_record_t* r = gen_probe(core->tag);
        if (r && r->units) {
            for (i = 0u; i < r->unit_count; i++) {
                if (gen_streq(r->units[i].code, code))
                    return &r->units[i];
            }
        }
        core = sldf_locale_parent_record(core);
    }
    return NULL;
}

const char* sldf_general_unit_preference(const char* locale,
                                         const char* category)
{
    const sldf_locale_record_t* core;
    size_t i;

    if (!category)
        return NULL;
    core = gen_core_anchor(locale);
    while (core) {
        const sldf_general_record_t* r = gen_probe(core->tag);
        if (r && r->unit_preferences) {
            for (i = 0u; i < r->unit_preference_count; i++) {
                if (gen_streq(r->unit_preferences[i].category, category))
                    return r->unit_preferences[i].unit;
            }
        }
        core = sldf_locale_parent_record(core);
    }
    return NULL;
}

const char* sldf_general_annotation(const char* locale,
                                    sucs_ex_char_t codepoint)
{
    const sldf_locale_record_t* core;

    core = gen_core_anchor(locale);
    while (core) {
        const sldf_general_record_t* r = gen_probe(core->tag);
        if (r && r->annotations) {
            size_t lo = 0u;
            size_t hi = r->annotation_count;
            while (lo < hi) {
                size_t mid = lo + (hi - lo) / 2u;
                if (r->annotations[mid].codepoint == codepoint)
                    return r->annotations[mid].label;
                if (r->annotations[mid].codepoint < codepoint)
                    lo = mid + 1u;
                else
                    hi = mid;
            }
        }
        core = sldf_locale_parent_record(core);
    }
    return NULL;
}

/* ── Pattern application ───────────────────────────────────────────── */

/* Apply a `{0}`/`{1}` pattern to two strings. Returns 1 on success, 0 when
 * the output buffer is too small. */
static int gen_apply2(const char* pattern, const char* a, const char* b,
                      char* out, size_t cap)
{
    size_t pos = 0u;
    const char* p = pattern;

    if (!pattern || !out || cap == 0u)
        return 0;
    out[0] = '\0';
    while (*p) {
        if (p[0] == '{' && p[1] == '0' && p[2] == '}') {
            if (!gen_append(out, cap, &pos, a))
                return 0;
            p += 3;
        } else if (p[0] == '{' && p[1] == '1' && p[2] == '}') {
            if (!gen_append(out, cap, &pos, b))
                return 0;
            p += 3;
        } else {
            if (!gen_append_char(out, cap, &pos, *p++))
                return 0;
        }
    }
    return 1;
}

static int gen_apply_variants(const char* base, const sldf_locale_id_t* id,
                              const char* display_locale, char* out, size_t cap)
{
    const char* pattern = sldf_general_variant_pattern(display_locale);
    char cur[512];
    char next[512];
    size_t k;
    int applied = 0;
    if (!base || !id || !out || cap == 0u) return 0;
    if (!pattern) return gen_copy(out,cap,base);
    cur[0] = '\0'; next[0] = '\0';
    for (k=0u;k<id->variant_count;k++){
        const char* vname=sldf_general_display_name(
            display_locale, SUTS_SLDF_GENERAL_NAME_VARIANT, id->variants[k]);
        if (vname){
            const char* input=applied?cur:base;
            if(!gen_apply2(pattern,input,vname,next,sizeof(next)))return 0;
            if(!gen_copy(cur,sizeof(cur),next))return 0;
            applied=1;
        }
    }
    return gen_copy(out,cap,applied?cur:base);
}

suts_sldf_status_t sldf_general_format_locale(
    const char* display_locale, const char* target_locale,
    char* out, size_t cap)
{
    sldf_locale_id_t id;
    suts_sldf_status_t st;
    const char* lang;
    const char* secondary = NULL;
    const char* pattern;
    char canon[SLDF_GENERAL_TAG_BUF];
    char combined_buf[256]; /* script + territory secondary component */

    if (!display_locale || !target_locale || !out)
        return SUTS_SLDF_ERR_INVALID_ARG;
    if (cap == 0u)
        return SUTS_SLDF_ERR_OVERFLOW;
    if (!gen_core_anchor(display_locale))
        return SUTS_SLDF_NOT_FOUND;

    st = sldf_locale_canonicalize(target_locale, canon, sizeof(canon));
    if (st != SUTS_SLDF_OK)
        return st;
    st = sldf_locale_id_parse(canon, &id);
    if (st != SUTS_SLDF_OK)
        return st;

    if (id.is_root) {
        lang = sldf_general_display_name(
            display_locale, SUTS_SLDF_GENERAL_NAME_LANGUAGE, "root");
        if (!lang)
            return SUTS_SLDF_NOT_FOUND;
        return gen_copy(out, cap, lang) ? SUTS_SLDF_OK
                                        : SUTS_SLDF_ERR_OVERFLOW;
    }

    lang = sldf_general_display_name(
        display_locale, SUTS_SLDF_GENERAL_NAME_LANGUAGE, id.language);
    if (!lang)
        return SUTS_SLDF_NOT_FOUND;

    if (id.territory[0]) {
        const char* territory_name = sldf_general_display_name(
            display_locale, SUTS_SLDF_GENERAL_NAME_TERRITORY, id.territory);
        if (territory_name) {
            const char* script_name = NULL;
            if (id.script[0])
                script_name = sldf_general_display_name(
                    display_locale, SUTS_SLDF_GENERAL_NAME_SCRIPT, id.script);
            if (script_name) {
                if (!gen_apply2("{0}, {1}", script_name, territory_name,
                                combined_buf, sizeof(combined_buf)))
                    return SUTS_SLDF_ERR_OVERFLOW;
                secondary = combined_buf;
            } else {
                secondary = territory_name;
            }
        } else if (id.script[0]) {
            secondary = sldf_general_display_name(
                display_locale, SUTS_SLDF_GENERAL_NAME_SCRIPT, id.script);
        }
    } else if (id.script[0]) {
        secondary = sldf_general_display_name(
            display_locale, SUTS_SLDF_GENERAL_NAME_SCRIPT, id.script);
    }

    if (secondary) {
        char base_buf[512];
        pattern = sldf_general_locale_pattern(display_locale);
        if (!pattern)
            return SUTS_SLDF_NOT_FOUND;
        if (!gen_apply2(pattern, lang, secondary, base_buf, sizeof(base_buf)))
            return SUTS_SLDF_ERR_OVERFLOW;
        if (!gen_apply_variants(base_buf, &id, display_locale, out, cap))
            return SUTS_SLDF_ERR_OVERFLOW;
        return SUTS_SLDF_OK;
    }

    if (!gen_apply_variants(lang, &id, display_locale, out, cap))
        return SUTS_SLDF_ERR_OVERFLOW;
    return SUTS_SLDF_OK;
}

suts_sldf_status_t sldf_general_segment_boundaries(
    const char* locale, sldf_general_segment_level_t level,
    const sucs_ex_char_t* text, size_t len,
    size_t* out_offsets, size_t cap, size_t* out_count)
{
    char canon[SLDF_GENERAL_TAG_BUF];
    suas_sts_level_t sts_level;
    suas_sts_state_t state;
    size_t i, count = 0u, written = 0u;
    if (!locale || !out_count)
        return SUTS_SLDF_ERR_INVALID_ARG;
    if (len > 0u && !text)
        return SUTS_SLDF_ERR_INVALID_ARG;
    if (cap > 0u && !out_offsets)
        return SUTS_SLDF_ERR_INVALID_ARG;
    if ((int)level < 0 || (int)level > 2)
        return SUTS_SLDF_ERR_INVALID_ARG;
    if (sldf_locale_canonicalize(locale, canon, sizeof(canon)) != SUTS_SLDF_OK)
        return SUTS_SLDF_ERR_BAD_TAG;
    if (!gen_core_anchor(canon))
        return SUTS_SLDF_NOT_FOUND;
    sts_level = level == SUTS_SLDF_SEG_GRAPHEME ? SUAS_STS_LEVEL_GRAPHEME :
                level == SUTS_SLDF_SEG_WORD ? SUAS_STS_LEVEL_WORD :
                                              SUAS_STS_LEVEL_SENTENCE;
    suas_sts_init(&state, sts_level);
    for (i = 0u; i < len; i++) {
        suas_sts_boundary_t b = suas_sts_evaluate(&state, text[i]);
        if (i > 0u && b != SUAS_STS_BOUNDARY_NONE)
            count++;
    }
    if (len > 0u) {
        (void)suas_sts_flush(&state);
        count++; /* end sentinel at len */
    }
    if (count > cap)
        return SUTS_SLDF_ERR_OVERFLOW;
    if (len == 0u) {
        *out_count = 0u;
        return SUTS_SLDF_OK;
    }
    suas_sts_init(&state, sts_level);
    for (i = 0u; i < len; i++) {
        suas_sts_boundary_t b = suas_sts_evaluate(&state, text[i]);
        if (i > 0u && b != SUAS_STS_BOUNDARY_NONE)
            out_offsets[written++] = i;
    }
    (void)suas_sts_flush(&state);
    out_offsets[written++] = len;
    *out_count = written;
    return SUTS_SLDF_OK;
}

/* ── List joining ──────────────────────────────────────────────────── */

/* Length of a `{0}`/`{1}` pattern where `a` and `b` have known lengths. */
static size_t gen_pattern_len(const char* pattern, size_t alen, size_t blen)
{
    size_t n = 0u;
    const char* p = pattern;

    if (!pattern)
        return 0u;
    while (*p) {
        if (p[0] == '{' && p[1] == '0' && p[2] == '}') {
            n += alen;
            p += 3;
        } else if (p[0] == '{' && p[1] == '1' && p[2] == '}') {
            n += blen;
            p += 3;
        } else {
            n++;
            p++;
        }
    }
    return n;
}

/* The accumulated value at `stage` is defined recursively:
 *   stage 0        -> items[0]
 *   stage n-1      -> end(stage n-2, items[n-1])         [last item]
 *   stage 1        -> start(items[0], items[1])           [n > 2]
 *   stage 1..n-2   -> middle(stage k-1, items[k])        [interior]
 * The two passes avoid temporary storage for the accumulated string. */
static size_t gen_stage_len(size_t stage, const char* const* items,
                            size_t count,
                            const sldf_general_list_patterns_t* pats)
{
    const char* pattern;

    if (stage == 0u)
        return gen_strlen(items[0]);
    if (stage == count - 1u)
        pattern = pats->end;
    else if (stage == 1u)
        pattern = pats->start;
    else
        pattern = pats->middle;
    return gen_pattern_len(pattern,
                           gen_stage_len(stage - 1u, items, count, pats),
                           gen_strlen(items[stage]));
}

static void gen_emit_stage(size_t stage, const char* const* items,
                           size_t count,
                           const sldf_general_list_patterns_t* pats,
                           char* out, size_t cap, size_t* pos);

static void gen_emit_pattern(const char* pattern, size_t prev_stage,
                             const char* next, const char* const* items,
                             size_t count,
                             const sldf_general_list_patterns_t* pats,
                             char* out, size_t cap, size_t* pos)
{
    const char* p = pattern;

    while (*p) {
        if (p[0] == '{' && p[1] == '0' && p[2] == '}') {
            gen_emit_stage(prev_stage, items, count, pats, out, cap, pos);
            p += 3;
        } else if (p[0] == '{' && p[1] == '1' && p[2] == '}') {
            (void)gen_append(out, cap, pos, next);
            p += 3;
        } else {
            (void)gen_append_char(out, cap, pos, *p++);
        }
    }
}

static void gen_emit_stage(size_t stage, const char* const* items,
                           size_t count,
                           const sldf_general_list_patterns_t* pats,
                           char* out, size_t cap, size_t* pos)
{
    const char* pattern;

    if (stage == 0u) {
        (void)gen_append(out, cap, pos, items[0]);
        return;
    }
    if (stage == count - 1u)
        pattern = pats->end;
    else if (stage == 1u)
        pattern = pats->start;
    else
        pattern = pats->middle;
    gen_emit_pattern(pattern, stage - 1u, items[stage], items, count, pats,
                     out, cap, pos);
}

suts_sldf_status_t sldf_general_list_join(
    const char* locale, const char* const* items, size_t count,
    char* out, size_t cap)
{
    const sldf_general_list_patterns_t* pats;
    size_t needed;
    size_t pos = 0u;

    if (!locale || (!items && count != 0u) || !out)
        return SUTS_SLDF_ERR_INVALID_ARG;
    if (cap == 0u)
        return SUTS_SLDF_ERR_OVERFLOW;

    if (count == 0u) {
        out[0] = '\0';
        return SUTS_SLDF_OK;
    }
    {
        size_t k;
        for (k = 0u; k < count; k++) {
            if (!items[k])
                return SUTS_SLDF_ERR_INVALID_ARG;
        }
    }
    if (count == 1u) {
        return gen_copy(out, cap, items[0]) ? SUTS_SLDF_OK
                                            : SUTS_SLDF_ERR_OVERFLOW;
    }

    pats = sldf_general_list_patterns(locale);
    if (!pats || !pats->start || !pats->middle || !pats->end)
        return SUTS_SLDF_NOT_FOUND;

    needed = gen_stage_len(count - 1u, items, count, pats);
    if (needed + 1u > cap)
        return SUTS_SLDF_ERR_OVERFLOW;
    out[0] = '\0';
    gen_emit_stage(count - 1u, items, count, pats, out, cap, &pos);
    out[pos] = '\0';
    return SUTS_SLDF_OK;
}

/* ── Consistency checking ──────────────────────────────────────────── */

static int gen_names_sorted(const sldf_general_name_t* arr, size_t n)
{
    size_t i;
    if (n && !arr)
        return 0;
    for (i = 0u; i < n; i++) {
        if (!arr[i].code || !arr[i].name)
            return 0;
        if (i > 0u && gen_strcmp(arr[i - 1u].code, arr[i].code) >= 0)
            return 0;
    }
    return 1;
}

static int gen_units_sorted(const sldf_general_unit_t* arr, size_t n)
{
    size_t i;
    if (n && !arr)
        return 0;
    for (i = 0u; i < n; i++) {
        if (!arr[i].code || !arr[i].display_name)
            return 0;
        if (i > 0u && gen_strcmp(arr[i - 1u].code, arr[i].code) >= 0)
            return 0;
    }
    return 1;
}

static int gen_prefs_sorted(const sldf_general_unit_preference_t* arr,
                            size_t n)
{
    size_t i;
    if (n && !arr)
        return 0;
    for (i = 0u; i < n; i++) {
        if (!arr[i].category || !arr[i].unit)
            return 0;
        if (i > 0u && gen_strcmp(arr[i - 1u].category, arr[i].category) >= 0)
            return 0;
    }
    return 1;
}

static int gen_annos_sorted(const sldf_general_annotation_t* arr, size_t n)
{
    size_t i;
    if (n && !arr)
        return 0;
    for (i = 0u; i < n; i++) {
        if (!arr[i].label)
            return 0;
        if (i > 0u && arr[i - 1u].codepoint >= arr[i].codepoint)
            return 0;
    }
    return 1;
}

static suts_sldf_status_t gen_fail(sldf_general_validation_t* out,
                                   sldf_general_validation_code_t code,
                                   size_t record, const char* message)
{
    if (out) {
        out->code = code;
        out->record = record;
        out->message = message;
    }
    return SUTS_SLDF_ERR_INVALID_DATA;
}

suts_sldf_status_t sldf_general_registry_validate(
    sldf_general_validation_t* out)
{
    const sldf_general_generated_t* g = &suts_sldf_general_generated;
    size_t i;
    size_t seen = 0u;

    if (out) {
        out->code = SUTS_SLDF_GENERAL_VALID_OK;
        out->record = (size_t)-1;
        out->message = "ok";
    }
    if (!g->records || g->record_count == 0u)
        return gen_fail(out, SUTS_SLDF_GENERAL_VALID_BAD_RECORD, (size_t)-1,
                        "empty General registry");
    if (!g->index || g->index_size == 0u ||
        (g->index_size & (g->index_size - 1u)) != 0u)
        return gen_fail(out, SUTS_SLDF_GENERAL_VALID_BAD_INDEX, (size_t)-1,
                        "General index is missing or not a power of two");

    for (i = 0u; i < g->record_count; i++) {
        const sldf_general_record_t* r = &g->records[i];
        size_t e;
        if (!r->tag || !gen_probe(r->tag))
            return gen_fail(out, SUTS_SLDF_GENERAL_VALID_BAD_TAG, i,
                            "General record tag is not reachable");
        if (i > 0u && gen_strcmp(g->records[i - 1u].tag, r->tag) >= 0)
            return gen_fail(out, SUTS_SLDF_GENERAL_VALID_BAD_TAG, i,
                            "General records are not sorted by tag");
        if ((r->locale_pattern && !gen_pattern2_valid(r->locale_pattern)) ||
            (r->script_pattern && !gen_pattern2_valid(r->script_pattern)) ||
            (r->territory_pattern &&
             !gen_pattern2_valid(r->territory_pattern)) ||
            (r->variant_pattern && !gen_pattern2_valid(r->variant_pattern)))
            return gen_fail(out, SUTS_SLDF_GENERAL_VALID_BAD_PATTERN, i,
                            "General component pattern is missing {0}/{1}");
        if (!gen_names_sorted(r->languages, r->language_count) ||
            !gen_names_sorted(r->scripts, r->script_count) ||
            !gen_names_sorted(r->territories, r->territory_count) ||
            !gen_names_sorted(r->variants, r->variant_count))
            return gen_fail(out, SUTS_SLDF_GENERAL_VALID_BAD_NAME, i,
                            "General display names are malformed or unsorted");
        if (r->has_direction > 1u || r->direction > 1u ||
            r->has_orientation > 1u || r->orientation > 1u ||
            r->has_measurement > 1u || r->measurement > 2u)
            return gen_fail(out, SUTS_SLDF_GENERAL_VALID_BAD_RECORD, i,
                            "General layout or measurement field is out of range");
        if ((r->exemplar_count && !r->exemplars) ||
            r->exemplar_count > SUTS_SLDF_GENERAL_EXEMPLAR_TYPE_COUNT)
            return gen_fail(out, SUTS_SLDF_GENERAL_VALID_BAD_EXEMPLAR, i,
                            "General exemplar array is malformed");
        for (e = 0u; e < r->exemplar_count; e++) {
            const sldf_general_exemplar_t* ex = &r->exemplars[e];
            size_t k;
            if (ex->type >= SUTS_SLDF_GENERAL_EXEMPLAR_TYPE_COUNT ||
                !ex->codepoints || ex->count == 0u)
                return gen_fail(out, SUTS_SLDF_GENERAL_VALID_BAD_EXEMPLAR, i,
                                "General exemplar set is malformed");
            for (k = 1u; k < ex->count; k++) {
                if (ex->codepoints[k - 1u] >= ex->codepoints[k])
                    return gen_fail(out, SUTS_SLDF_GENERAL_VALID_BAD_EXEMPLAR,
                                    i, "General exemplar set is unsorted");
            }
        }
        if (r->delimiters) {
            if (!r->delimiters->start || !r->delimiters->end ||
                !r->delimiters->alternate_start ||
                !r->delimiters->alternate_end ||
                !r->delimiters->list_separator)
                return gen_fail(out, SUTS_SLDF_GENERAL_VALID_BAD_DELIMITER, i,
                                "General delimiters are incomplete");
        }
        if (r->list_patterns) {
            if (!gen_pattern2_valid(r->list_patterns->start) ||
                !gen_pattern2_valid(r->list_patterns->middle) ||
                !gen_pattern2_valid(r->list_patterns->end))
                return gen_fail(out, SUTS_SLDF_GENERAL_VALID_BAD_LIST, i,
                                "General list patterns are incomplete or "
                                "missing {0}/{1}");
        }
        if (!gen_units_sorted(r->units, r->unit_count))
            return gen_fail(out, SUTS_SLDF_GENERAL_VALID_BAD_UNIT, i,
                            "General units are malformed or unsorted");
        {
            size_t ui;
            for (ui = 0u; ui < r->unit_count; ui++) {
                const char* pat = r->units[ui].pattern;
                if (pat && (!pat[0] || !gen_contains(pat, "{0}")))
                    return gen_fail(out, SUTS_SLDF_GENERAL_VALID_BAD_UNIT, i,
                                    "General unit pattern is empty or "
                                    "missing {0}");
            }
        }
        if (!gen_prefs_sorted(r->unit_preferences, r->unit_preference_count))
            return gen_fail(out, SUTS_SLDF_GENERAL_VALID_BAD_PREFERENCE, i,
                            "General unit preferences are malformed or unsorted");
        if (!gen_annos_sorted(r->annotations, r->annotation_count))
            return gen_fail(out, SUTS_SLDF_GENERAL_VALID_BAD_ANNOTATION, i,
                            "General annotations are malformed or unsorted");
        if (r->context_ui_list_or_menu > SUTS_SLDF_GENERAL_TRANSFORM_LOWERCASE ||
            r->context_stand_alone > SUTS_SLDF_GENERAL_TRANSFORM_LOWERCASE)
            return gen_fail(out, SUTS_SLDF_GENERAL_VALID_BAD_CONTEXT, i,
                            "General context transform is out of range");
    }

    for (i = 0u; i < g->index_size; i++) {
        uint16_t v = g->index[i];
        if (v != SLDF_GENERAL_INDEX_EMPTY) {
            if ((size_t)v >= g->record_count)
                return gen_fail(out, SUTS_SLDF_GENERAL_VALID_BAD_INDEX, i,
                                "General index points past the record table");
            seen++;
        }
    }
    if (seen != g->record_count)
        return gen_fail(out, SUTS_SLDF_GENERAL_VALID_BAD_INDEX, (size_t)-1,
                        "General index does not reach every record");

    if (out) {
        out->code = SUTS_SLDF_GENERAL_VALID_OK;
        out->record = (size_t)-1;
        out->message = "ok";
    }
    return SUTS_SLDF_OK;
}
