/* SUTS-003 — Phase 3 Numbers runtime. Freestanding C99, no allocation. */

#include "suts/suts_sldf_numbers.h"
#include "suts/suts_sldf_core.h"
#include "generated/suts_sldf_numbers_data.h"

#define NUM_INDEX_EMPTY ((uint16_t)0xFFFFu)
#define NUM_TAG_BUF     64u

/* ── String helpers ────────────────────────────────────────────────── */

static int num_streq(const char* a, const char* b)
{
    size_t i = 0u;
    if (!a || !b) return 0;
    while (a[i] && b[i]) {
        if (a[i] != b[i]) return 0;
        i++;
    }
    return a[i] == b[i];
}

static int num_strcmp(const char* a, const char* b)
{
    size_t i = 0u;
    if (!a || !b) return a ? 1 : (b ? -1 : 0);
    while (a[i] && b[i] && a[i] == b[i]) i++;
    return (int)(unsigned char)a[i] - (int)(unsigned char)b[i];
}

static int num_ieq(const char* a, const char* b)
{
    size_t i = 0u;
    if (!a || !b) return 0;
    for (;;) {
        char ca = a[i], cb = b[i];
        if (ca >= 'A' && ca <= 'Z') ca = (char)(ca - 'A' + 'a');
        if (cb >= 'A' && cb <= 'Z') cb = (char)(cb - 'A' + 'a');
        if (ca != cb) return 0;
        if (!ca) return 1;
        i++;
    }
}

static int num_digit(char c) { return c >= '0' && c <= '9'; }
static size_t num_strlen(const char* s)
{
    size_t n = 0u;
    if (!s) return 0u;
    while (s[n]) n++;
    return n;
}

/* ── Output and UTF-8 helpers ──────────────────────────────────────── */

static int num_emit(sucs_ex_char_t* out, size_t cap, size_t* pos,
                    sucs_ex_char_t cp)
{
    if (!out || !pos || cap == 0u) return 0;
    if (*pos + 1u >= cap) return 0;
    out[(*pos)++] = cp;
    return 1;
}

static int num_utf8_get(const char* s, size_t* consumed, sucs_ex_char_t* out)
{
    const unsigned char* p = (const unsigned char*)s;
    unsigned char c;
    size_t need, i;
    unsigned long cp;
    if (!s || !s[0] || !consumed || !out) return 0;
    c = p[0];
    if (c < 0x80u) { *consumed = 1u; *out = c; return 1; }
    if (c >= 0xC2u && c <= 0xDFu) { need = 1u; cp = (unsigned long)(c & 0x1Fu); }
    else if (c >= 0xE0u && c <= 0xEFu) { need = 2u; cp = (unsigned long)(c & 0x0Fu); }
    else if (c >= 0xF0u && c <= 0xF4u) { need = 3u; cp = (unsigned long)(c & 0x07u); }
    else return 0;
    for (i = 1u; i <= need; i++) {
        if (p[i] == 0u || (p[i] & 0xC0u) != 0x80u) return 0;
        cp = (cp << 6u) | (unsigned long)(p[i] & 0x3Fu);
    }
    *consumed = need + 1u;
    *out = (sucs_ex_char_t)cp;
    return 1;
}

static int num_emit_utf8(sucs_ex_char_t* out, size_t cap, size_t* pos,
                         const char* s)
{
    size_t i = 0u;
    int ok = 1;
    if (!s) return ok;
    while (s[i]) {
        sucs_ex_char_t cp = (sucs_ex_char_t)(unsigned char)s[i];
        size_t used = 1u;
        if (num_utf8_get(s + i, &used, &cp)) {
            ok &= num_emit(out, cap, pos, cp);
            i += used;
        } else {
            ok &= num_emit(out, cap, pos, cp);
            i++;
        }
    }
    return ok;
}

/* ── Registry ──────────────────────────────────────────────────────── */

static uint32_t num_hash(const char* s)
{
    uint32_t h = SUTS_SLDF_FNV_OFFSET_BASIS;
    while (s && *s) { h ^= (uint8_t)*s++; h *= SUTS_SLDF_FNV_PRIME; }
    return h;
}

static const sldf_number_record_t* num_probe(const char* tag)
{
    const sldf_numbers_generated_t* g = &suts_sldf_numbers_generated;
    uint32_t mask, h, start;
    if (!tag || !g->records || !g->index || !g->index_size) return NULL;
    if ((g->index_size & (g->index_size - 1u)) != 0u) return NULL;
    mask = (uint32_t)(g->index_size - 1u);
    h = num_hash(tag) & mask;
    start = h;
    for (;;) {
        uint16_t v = g->index[h];
        if (v == NUM_INDEX_EMPTY) return NULL;
        if ((size_t)v < g->record_count && num_streq(g->records[v].tag, tag))
            return &g->records[v];
        h = (h + 1u) & mask;
        if (h == start) return NULL;
    }
}

static const sldf_locale_record_t* num_core_anchor(const char* locale)
{
    const sldf_locale_record_t* core;
    sldf_locale_id_t id;
    char buf[NUM_TAG_BUF];
    if (!locale) return NULL;
    core = sldf_locale_lookup(locale);
    if (core) return core;
    if (sldf_locale_id_parse(locale, &id) != SUTS_SLDF_OK) return NULL;
    while (!id.is_root) {
        if (id.variant_count > 0u) {
            id.variant_count--;
            id.variants[id.variant_count][0] = '\0';
        } else if (id.territory[0]) id.territory[0] = '\0';
        else if (id.script[0]) id.script[0] = '\0';
        else { id.language[0] = '\0'; id.is_root = 1u; }
        if (sldf_locale_id_format(&id, buf, sizeof(buf)) != SUTS_SLDF_OK)
            return NULL;
        core = sldf_locale_lookup(buf);
        if (core) return core;
    }
    return sldf_locale_lookup("root");
}

const char* sldf_numbers_version_string(void) { return "1.0.0"; }
const char* sldf_numbers_data_version(void) { return suts_sldf_numbers_generated.data_version; }
const char* sldf_numbers_schema_version(void) { return suts_sldf_numbers_generated.schema_version; }
size_t sldf_numbers_registry_count(void) { return suts_sldf_numbers_generated.record_count; }

const sldf_number_record_t* sldf_numbers_record_at(size_t index)
{
    if (index >= suts_sldf_numbers_generated.record_count ||
        !suts_sldf_numbers_generated.records) return NULL;
    return &suts_sldf_numbers_generated.records[index];
}

const sldf_number_record_t* sldf_numbers_record(const char* tag)
{
    const sldf_locale_record_t* core = sldf_locale_lookup(tag);
    if (!core || !core->tag) return NULL;
    return num_probe(core->tag);
}

/* ── Inherited per-system lookup ───────────────────────────────────── */

static const sldf_number_system_t* num_find_system_in(
    const sldf_number_record_t* rec, const char* id)
{
    size_t i;
    if (!rec || !id || !rec->systems) return NULL;
    for (i = 0u; i < rec->system_count; i++)
        if (num_streq(rec->systems[i].id, id)) return &rec->systems[i];
    return NULL;
}

typedef int (*num_sys_pred_t)(const sldf_number_system_t* sys,
                              const void* ctx);

static int num_find_any(const sldf_number_system_t* sys, const void* ctx)
{
    (void)sys; (void)ctx; return 1;
}

static const char* num_resolve_system_id(const char* locale,
                                         const char* number_system)
{
    const char* id;
    if (number_system && number_system[0]) return number_system;
    id = sldf_numbers_default_system(locale);
    return id && id[0] ? id : "latn";
}

static const sldf_number_system_t* num_find_system_with(
    const char* locale, const char* number_system, num_sys_pred_t pred,
    const void* ctx)
{
    const sldf_locale_record_t* core;
    const char* id = num_resolve_system_id(locale, number_system);
    if (!pred) pred = num_find_any;
    core = num_core_anchor(locale);
    while (core) {
        const sldf_number_record_t* rec = num_probe(core->tag);
        const sldf_number_system_t* sys = num_find_system_in(rec, id);
        if (sys && pred(sys, ctx)) return sys;
        core = sldf_locale_parent_record(core);
    }
    return NULL;
}

const char* sldf_numbers_default_system(const char* locale)
{
    const sldf_locale_record_t* core = num_core_anchor(locale);
    while (core) {
        const sldf_number_record_t* rec = num_probe(core->tag);
        if (rec && rec->default_system && rec->default_system[0])
            return rec->default_system;
        core = sldf_locale_parent_record(core);
    }
    return "latn";
}

static int pred_digits(const sldf_number_system_t* s, const void* c)
{ (void)c; return s->has_digits; }

enum {
    FIELD_DECIMAL = 0, FIELD_GROUP, FIELD_PLUS, FIELD_MINUS,
    FIELD_PERCENT, FIELD_PER_MILLE, FIELD_INFINITY
};

typedef struct { int field; } field_ctx_t;

static int pred_field(const sldf_number_system_t* s, const void* vctx)
{
    const field_ctx_t* ctx = (const field_ctx_t*)vctx;
    switch (ctx->field) {
    case FIELD_DECIMAL: return s->has_decimal;
    case FIELD_GROUP: return s->has_group;
    case FIELD_PLUS: return s->has_plus;
    case FIELD_MINUS: return s->has_minus;
    case FIELD_PERCENT: return s->has_percent;
    case FIELD_PER_MILLE: return s->has_per_mille;
    case FIELD_INFINITY: return s->has_infinity;
    default: return 0;
    }
}

static sucs_ex_char_t num_field_get(const sldf_number_system_t* s, int field,
                                    sucs_ex_char_t fallback)
{
    if (!s) return fallback;
    switch (field) {
    case FIELD_DECIMAL: return s->has_decimal ? s->decimal : fallback;
    case FIELD_GROUP: return s->has_group ? s->group : fallback;
    case FIELD_PLUS: return s->has_plus ? s->plus : fallback;
    case FIELD_MINUS: return s->has_minus ? s->minus : fallback;
    case FIELD_PERCENT: return s->has_percent ? s->percent : fallback;
    case FIELD_PER_MILLE: return s->has_per_mille ? s->per_mille : fallback;
    case FIELD_INFINITY: return s->has_infinity ? s->infinity : fallback;
    default: return fallback;
    }
}

static sucs_ex_char_t num_get_cp(const char* locale, const char* system,
                                 int field, sucs_ex_char_t fallback)
{
    field_ctx_t ctx;
    ctx.field = field;
    return num_field_get(
        num_find_system_with(locale, system, pred_field, &ctx),
        field, fallback);
}

enum {
    PAT_DECIMAL = 0, PAT_PERCENT, PAT_SCIENTIFIC, PAT_CURRENCY,
    PAT_CURRENCY_ACCOUNTING
};

typedef struct { int kind; } pattern_ctx_t;

static int pred_pattern(const sldf_number_system_t* s, const void* vctx)
{
    const pattern_ctx_t* ctx = (const pattern_ctx_t*)vctx;
    switch (ctx->kind) {
    case PAT_DECIMAL: return s->decimal_pattern != NULL;
    case PAT_PERCENT: return s->percent_pattern != NULL;
    case PAT_SCIENTIFIC: return s->scientific_pattern != NULL;
    case PAT_CURRENCY: return s->currency_pattern != NULL;
    case PAT_CURRENCY_ACCOUNTING: return s->currency_accounting_pattern != NULL;
    default: return 0;
    }
}

static const char* num_get_pattern(const char* locale, const char* system,
                                   int kind)
{
    pattern_ctx_t ctx;
    const sldf_number_system_t* s;
    ctx.kind = kind;
    s = num_find_system_with(locale, system, pred_pattern, &ctx);
    if (!s) return NULL;
    switch (kind) {
    case PAT_DECIMAL: return s->decimal_pattern;
    case PAT_PERCENT: return s->percent_pattern;
    case PAT_SCIENTIFIC: return s->scientific_pattern;
    case PAT_CURRENCY: return s->currency_pattern;
    case PAT_CURRENCY_ACCOUNTING: return s->currency_accounting_pattern;
    default: return NULL;
    }
}

/* Public inherited symbol API. */
bool sldf_numbers_digits(const char* locale, const char* number_system,
                         sucs_ex_char_t out_digits[SUTS_SLDF_NUMBERS_DIGIT_COUNT])
{
    const sldf_number_system_t* sys;
    size_t i;
    if (!out_digits) return false;
    sys = num_find_system_with(locale, number_system, pred_digits, NULL);
    if (!sys) return false;
    for (i = 0u; i < SUTS_SLDF_NUMBERS_DIGIT_COUNT; i++)
        out_digits[i] = sys->digits[i];
    return true;
}

sucs_ex_char_t sldf_numbers_decimal_separator(const char* locale, const char* number_system)
{ return num_get_cp(locale, number_system, FIELD_DECIMAL, (sucs_ex_char_t)'.'); }
sucs_ex_char_t sldf_numbers_group_separator(const char* locale, const char* number_system)
{ return num_get_cp(locale, number_system, FIELD_GROUP, (sucs_ex_char_t)','); }
sucs_ex_char_t sldf_numbers_plus_sign(const char* locale, const char* number_system)
{ return num_get_cp(locale, number_system, FIELD_PLUS, (sucs_ex_char_t)'+'); }
sucs_ex_char_t sldf_numbers_minus_sign(const char* locale, const char* number_system)
{ return num_get_cp(locale, number_system, FIELD_MINUS, (sucs_ex_char_t)'-'); }
sucs_ex_char_t sldf_numbers_percent_sign(const char* locale, const char* number_system)
{ return num_get_cp(locale, number_system, FIELD_PERCENT, (sucs_ex_char_t)'%'); }
sucs_ex_char_t sldf_numbers_per_mille_sign(const char* locale, const char* number_system)
{ return num_get_cp(locale, number_system, FIELD_PER_MILLE, (sucs_ex_char_t)0x2030u); }
sucs_ex_char_t sldf_numbers_infinity(const char* locale, const char* number_system)
{ return num_get_cp(locale, number_system, FIELD_INFINITY, (sucs_ex_char_t)0x221Eu); }

const char* sldf_numbers_nan(const char* locale, const char* number_system)
{
    const sldf_locale_record_t* core = num_core_anchor(locale);
    const char* id = num_resolve_system_id(locale, number_system);
    while (core) {
        const sldf_number_record_t* rec = num_probe(core->tag);
        const sldf_number_system_t* sys = num_find_system_in(rec, id);
        if (sys && sys->nan) return sys->nan;
        core = sldf_locale_parent_record(core);
    }
    return NULL;
}

const char* sldf_numbers_decimal_pattern(const char* locale, const char* number_system)
{ return num_get_pattern(locale, number_system, PAT_DECIMAL); }
const char* sldf_numbers_percent_pattern(const char* locale, const char* number_system)
{ return num_get_pattern(locale, number_system, PAT_PERCENT); }
const char* sldf_numbers_scientific_pattern(const char* locale, const char* number_system)
{ return num_get_pattern(locale, number_system, PAT_SCIENTIFIC); }
const char* sldf_numbers_currency_pattern(const char* locale, const char* number_system)
{ return num_get_pattern(locale, number_system, PAT_CURRENCY); }
const char* sldf_numbers_currency_accounting_pattern(const char* locale, const char* number_system)
{ return num_get_pattern(locale, number_system, PAT_CURRENCY_ACCOUNTING); }

bool sldf_numbers_grouping(const char* locale, const char* number_system,
                           uint8_t* primary, uint8_t* secondary)
{
    const sldf_locale_record_t* core;
    const char* id = num_resolve_system_id(locale, number_system);
    core = num_core_anchor(locale);
    while (core) {
        const sldf_number_record_t* rec = num_probe(core->tag);
        const sldf_number_system_t* sys = num_find_system_in(rec, id);
        if (sys && sys->has_grouping) {
            if (primary) *primary = sys->grouping_primary;
            if (secondary) *secondary = sys->grouping_secondary;
            return true;
        }
        core = sldf_locale_parent_record(core);
    }
    return false;
}

/* ── Currency ──────────────────────────────────────────────────────── */

const sldf_number_currency_t* sldf_numbers_currency(const char* locale,
                                                    const char* code)
{
    const sldf_locale_record_t* core;
    size_t i;
    if (!code || !code[0]) return NULL;
    core = num_core_anchor(locale);
    while (core) {
        const sldf_number_record_t* rec = num_probe(core->tag);
        if (rec && rec->currencies) {
            for (i = 0u; i < rec->currency_count; i++)
                if (num_ieq(rec->currencies[i].code, code))
                    return &rec->currencies[i];
        }
        core = sldf_locale_parent_record(core);
    }
    return NULL;
}

const char* sldf_numbers_currency_symbol(const char* locale, const char* code)
{
    const sldf_number_currency_t* cur = sldf_numbers_currency(locale, code);
    return cur && cur->symbol ? cur->symbol : code;
}

const char* sldf_numbers_currency_name(const char* locale, const char* code)
{
    const sldf_number_currency_t* cur = sldf_numbers_currency(locale, code);
    if (cur && cur->name) return cur->name;
    return sldf_numbers_currency_symbol(locale, code);
}

/* ── Canonical decimal parsing ─────────────────────────────────────── */

typedef struct {
    int negative;
    const char* int_digits; size_t int_len;
    const char* frac_digits; size_t frac_len;
} num_decimal_t;

static int num_parse_decimal(const char* value, num_decimal_t* d)
{
    const char* p = value;
    int any = 0, nonzero = 0;
    size_t k;
    if (!value || !d) return 0;
    d->negative = 0;
    d->int_digits = NULL; d->int_len = 0u;
    d->frac_digits = NULL; d->frac_len = 0u;
    if (*p == '-') { d->negative = 1; p++; }
    else if (*p == '+') p++;
    d->int_digits = p;
    while (num_digit(*p)) { p++; any = 1; }
    d->int_len = (size_t)(p - d->int_digits);
    if (*p == '.') {
        p++;
        d->frac_digits = p;
        while (num_digit(*p)) { p++; any = 1; }
        d->frac_len = (size_t)(p - d->frac_digits);
    }
    if (!any || *p != '\0') return 0;
    if (!d->int_len) d->int_digits = p;
    if (!d->frac_len) d->frac_digits = p;
    for (k = 0u; k < d->int_len; k++)
        if (d->int_digits[k] != '0') nonzero = 1;
    for (k = 0u; k < d->frac_len; k++)
        if (d->frac_digits[k] != '0') nonzero = 1;
    if (!nonzero) d->negative = 0;
    return 1;
}

static char num_iSrc(const num_decimal_t* d, size_t k)
{
    if (k < d->int_len) return d->int_digits[k];
    k -= d->int_len;
    return k < d->frac_len ? d->frac_digits[k] : '0';
}

/* ── Pattern parsing ───────────────────────────────────────────────── */

typedef struct {
    int    num_start_set;
    size_t num_start;
    size_t num_end;
    size_t min_int;
    size_t min_frac;
    size_t max_frac;
    int    has_grouping;
    uint8_t grouping_primary;
    uint8_t grouping_secondary;
    int    scale;
} num_pattern_t;

static size_t num_count_ch(char c, const char* s, size_t n)
{
    size_t i, count = 0u;
    for (i = 0u; i < n; i++) if (s[i] == c) count++;
    return count;
}

static void num_infer_grouping(const char* integer, size_t n,
                               uint8_t* primary, uint8_t* secondary,
                               uint8_t fallback_primary,
                               uint8_t fallback_secondary)
{
    size_t k, p = 0u, s = 0u;
    const char* first_comma = NULL, *last_comma = NULL, *next_comma = NULL;
    *primary = fallback_primary ? fallback_primary : 3u;
    *secondary = fallback_secondary ? fallback_secondary : *primary;
    for (k = 0u; k < n; k++) {
        if (integer[k] == ',') {
            if (!first_comma) first_comma = integer + k;
            last_comma = integer + k;
        }
    }
    if (!last_comma) return;
    for (k = (size_t)(last_comma - integer) + 1u; k < n; k++)
        if (integer[k] == '#' || integer[k] == '0') p++;
    if (p) *primary = (uint8_t)p;
    if (first_comma != last_comma) {
        size_t start = (size_t)(first_comma - integer) + 1u;
        size_t stop = n;
        size_t j;
        for (j = start; j < n; j++) {
            if (integer[j] == ',') { next_comma = integer + j; break; }
        }
        if (next_comma) stop = (size_t)(next_comma - integer);
        for (k = start; k < stop; k++)
            if (integer[k] == '#' || integer[k] == '0') s++;
        if (s) *secondary = (uint8_t)s;
    } else *secondary = *primary;
}

static int num_parse_pattern_prefix(const char* pattern, size_t len,
                                    num_pattern_t* pat, uint8_t inherited_p,
                                    uint8_t inherited_s)
{
    size_t i, int_end;
    size_t dot_pos = (size_t)-1u;
    pat->num_start_set = 0; pat->num_start = len; pat->num_end = len;
    pat->min_int = 0u; pat->min_frac = 0u; pat->max_frac = 0u;
    pat->has_grouping = 0; pat->scale = 0;
    pat->grouping_primary = inherited_p ? inherited_p : 3u;
    pat->grouping_secondary = inherited_s ? inherited_s : pat->grouping_primary;

    for (i = 0u; i < len; i++) {
        if (pattern[i] == '#' || pattern[i] == '0') {
            pat->num_start = i; pat->num_start_set = 1; break;
        }
    }
    if (!pat->num_start_set) return 0;
    i = pat->num_start;
    while (i < len && (pattern[i] == '#' || pattern[i] == '0' ||
                       pattern[i] == ',')) i++;
    int_end = i;
    if (i < len && pattern[i] == '.') {
        dot_pos = i; i++;
        while (i < len && (pattern[i] == '#' || pattern[i] == '0')) i++;
    }
    pat->num_end = i;
    pat->min_int = num_count_ch('0', pattern + pat->num_start,
                                int_end - pat->num_start);
    pat->has_grouping = num_count_ch(',', pattern + pat->num_start,
                                     int_end - pat->num_start) != 0u;
    if (dot_pos != (size_t)-1u) {
        size_t frac_start = dot_pos + 1u;
        size_t frac_end = pat->num_end;
        pat->min_frac = num_count_ch('0', pattern + frac_start,
                                     frac_end - frac_start);
        pat->max_frac = num_count_ch('0', pattern + frac_start,
                                     frac_end - frac_start) +
                        num_count_ch('#', pattern + frac_start,
                                     frac_end - frac_start);
    }
    if (pat->has_grouping)
        num_infer_grouping(pattern + pat->num_start, int_end - pat->num_start,
                          &pat->grouping_primary, &pat->grouping_secondary,
                          inherited_p, inherited_s);
    for (i = 0u; i < len; i++) {
        if (pattern[i] == '%') pat->scale = 2;
        if (i + 2u < len &&
            (unsigned char)pattern[i] == 0xE2u &&
            (unsigned char)pattern[i + 1u] == 0x80u &&
            (unsigned char)pattern[i + 2u] == 0xB0u) pat->scale = 3;
    }
    return 1;
}

/* ── Number rendering ──────────────────────────────────────────────── */

static char num_rounded_digit(const num_decimal_t* d, int round_up,
                              size_t carry_pos, int carry_all, size_t pos)
{
    char c;
    if (!round_up) return num_iSrc(d, pos);
    if (carry_all) return pos == 0u ? '1' : '0';
    c = num_iSrc(d, pos);
    if (pos == carry_pos) return (char)(c + 1);
    if (pos > carry_pos) return '0';
    return c;
}

static int num_emit_number(sucs_ex_char_t* out, size_t cap, size_t* pos,
                           const num_decimal_t* d, const num_pattern_t* pat,
                           size_t scale, sucs_ex_char_t decimal_cp,
                           sucs_ex_char_t group_cp,
                           const sucs_ex_char_t digits[10], int rounding_mode)
{
    size_t iSrcLen = d->int_len + scale;
    size_t iSrcStart = iSrcLen, k, render_pos = 0u;
    size_t available_int = 0u, render_int_len, pad_len;
    size_t fraction_available, fraction_len;
    size_t first_boundary;
    int ok = 1, grouping = pat->has_grouping;
    uint8_t grouping_primary = pat->grouping_primary ? pat->grouping_primary : 3u;
    uint8_t grouping_secondary = pat->grouping_secondary ?
                                 pat->grouping_secondary : grouping_primary;

    {
        size_t frac_avail_pre = d->frac_len > scale ? d->frac_len - scale : 0u;
        size_t retained_total = iSrcLen + pat->max_frac;
        int rounding_active = frac_avail_pre > pat->max_frac;
        int round_up = 0, carry_all = 0;
        size_t carry_pos = 0u, effective_int_len = iSrcLen, p;
        if (rounding_active) {
            size_t disc = retained_total;
            char first = num_iSrc(d, disc);
            {
                int any_nonzero = 0;
                for (p = disc + 1u; p < d->int_len + d->frac_len; p++) {
                    if (num_iSrc(d, p) != '0') { any_nonzero = 1; break; }
                }
                switch (rounding_mode) {
                case SUTS_SLDF_NUMBER_ROUND_DOWN:
                    round_up = 0;
                    break;
                case SUTS_SLDF_NUMBER_ROUND_UP:
                    round_up = (first != '0' || any_nonzero) ? 1 : 0;
                    break;
                case SUTS_SLDF_NUMBER_ROUND_HALF_UP:
                    round_up = (first >= '5') ? 1 : 0;
                    break;
                case SUTS_SLDF_NUMBER_ROUND_HALF_DOWN:
                    round_up = (first > '5' || (first == '5' && any_nonzero)) ? 1 : 0;
                    break;
                case SUTS_SLDF_NUMBER_ROUND_HALF_EVEN:
                default:
                    if (first > '5') {
                        round_up = 1;
                    } else if (first == '5') {
                        if (any_nonzero) {
                            round_up = 1;
                        } else {
                            char last = retained_total > 0u ? num_iSrc(d, retained_total - 1u) : '0';
                            if (((last - '0') & 1) != 0) round_up = 1;
                        }
                    }
                    break;
                }
            }
            if (round_up) {
                int found = 0;
                for (p = retained_total; p > 0u; p--) {
                    if (num_iSrc(d, p - 1u) != '9') { carry_pos = p - 1u; found = 1; break; }
                }
                if (!found) { carry_all = 1; effective_int_len = iSrcLen + 1u; }
            }
        }
        /* Recompute start over effective (possibly rounded) integer digits. */
        iSrcStart = effective_int_len;
        for (k = 0u; k < effective_int_len; k++) {
            if (num_rounded_digit(d, round_up, carry_pos, carry_all, k) != '0') { iSrcStart = k; break; }
        }
        if (iSrcStart != effective_int_len) available_int = effective_int_len - iSrcStart;
        render_int_len = available_int;
        if (render_int_len < pat->min_int) render_int_len = pat->min_int;
        if (render_int_len == 0u) render_int_len = 1u;
        pad_len = render_int_len - available_int;
        if (grouping_primary == grouping_secondary) {
            first_boundary = render_int_len % grouping_primary;
            if (!first_boundary) first_boundary = grouping_primary;
        } else first_boundary = grouping_primary;
        if (!grouping || render_int_len <= grouping_primary)
            first_boundary = render_int_len;
        while (render_pos < render_int_len) {
            char c = '0';
            if (render_pos >= pad_len && iSrcStart != effective_int_len)
                c = num_rounded_digit(d, round_up, carry_pos, carry_all,
                                      iSrcStart + (render_pos - pad_len));
            if (render_pos > 0u && grouping && render_int_len > grouping_primary) {
                int separator = 0;
                if (render_pos == first_boundary) separator = 1;
                else if (render_pos > first_boundary &&
                         ((render_pos - first_boundary) % grouping_secondary) == 0u)
                    separator = 1;
                if (separator) ok &= num_emit(out, cap, pos, group_cp);
            }
            {
                int digit = (c >= '0' && c <= '9') ? (int)(c - '0') : 0;
                ok &= num_emit(out, cap, pos, digits[digit]);
            }
            render_pos++;
        }
        fraction_available = d->frac_len > scale ? d->frac_len - scale : 0u;
        fraction_len = rounding_active ? pat->max_frac : fraction_available;
        if (fraction_len < pat->min_frac) fraction_len = pat->min_frac;
        while (fraction_len > pat->min_frac &&
               num_rounded_digit(d, round_up, carry_pos, carry_all,
                                 iSrcLen + (carry_all ? 1u : 0u) + (fraction_len - 1u)) == '0')
            fraction_len--;
        if (fraction_len > 0u || pat->min_frac > 0u) {
            ok &= num_emit(out, cap, pos, decimal_cp);
            for (k = 0u; k < fraction_len; k++) {
                char c = num_rounded_digit(d, round_up, carry_pos, carry_all,
                                           iSrcLen + (carry_all ? 1u : 0u) + k);
                int digit = (c >= '0' && c <= '9') ? (int)(c - '0') : 0;
                ok &= num_emit(out, cap, pos, digits[digit]);
            }
        }
        return ok;
    }
}

static int num_match_currency(const char* p, size_t i, size_t len, int n)
{
    int k;
    if (i + (size_t)(n * 2) > len) return 0;
    for (k = 0; k < n; k++) {
        if ((unsigned char)p[i + (size_t)(k * 2)] != 0xC2u ||
            (unsigned char)p[i + (size_t)(k * 2) + 1u] != 0xA4u) return 0;
    }
    return 1;
}

static int num_render_pattern(sucs_ex_char_t* out, size_t cap, size_t* pos,
                              const char* pattern, size_t pattern_len,
                              const num_decimal_t* value, int auto_minus,
                              size_t scale, sucs_ex_char_t decimal_cp,
                              sucs_ex_char_t group_cp, sucs_ex_char_t minus_cp,
                              sucs_ex_char_t percent_cp,
                              sucs_ex_char_t per_mille_cp,
                              const char* currency_code,
                              const char* currency_symbol,
                              const char* currency_name,
                              uint8_t inherited_p, uint8_t inherited_s,
                              const sucs_ex_char_t digits[10], int rounding_mode)
{
    num_pattern_t pat;
    size_t i = 0u;
    int num_done = 0, ok = 1;
    if (!num_parse_pattern_prefix(pattern, pattern_len, &pat,
                                  inherited_p, inherited_s)) return 0;

    while (i < pattern_len) {
        if (!num_done && i == pat.num_start) {
            if (auto_minus) ok &= num_emit(out, cap, pos, minus_cp);
            ok &= num_emit_number(out, cap, pos, value, &pat, scale,
                                  decimal_cp, group_cp, digits, rounding_mode);
            i = pat.num_end; num_done = 1; continue;
        }
        if (pattern[i] == '%') {
            ok &= num_emit(out, cap, pos, percent_cp); i++; continue;
        }
        if (i + 2u < pattern_len &&
            (unsigned char)pattern[i] == 0xE2u &&
            (unsigned char)pattern[i + 1u] == 0x80u &&
            (unsigned char)pattern[i + 2u] == 0xB0u) {
            ok &= num_emit(out, cap, pos, per_mille_cp); i += 3u; continue;
        }
        if (num_match_currency(pattern, i, pattern_len, 3)) {
            ok &= num_emit_utf8(out, cap, pos, currency_name); i += 6u; continue;
        }
        if (num_match_currency(pattern, i, pattern_len, 2)) {
            ok &= num_emit_utf8(out, cap, pos, currency_code); i += 4u; continue;
        }
        if (num_match_currency(pattern, i, pattern_len, 1)) {
            ok &= num_emit_utf8(out, cap, pos, currency_symbol); i += 2u; continue;
        }
        {
            sucs_ex_char_t cp = 0;
            size_t used = 1u;
            if (num_utf8_get(pattern + i, &used, &cp)) {
                if (cp == 0xA4u) i += used;
                else { ok &= num_emit(out, cap, pos, cp); i += used; }
            } else i++;
        }
    }
    return ok;
}

static suts_sldf_status_t num_format_with_pattern(
    const char* locale, const char* number_system, const char* value,
    const char* pattern, const char* currency_code, int rounding_mode,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    num_decimal_t d;
    const sldf_number_system_t* digits_sys;
    const sldf_number_currency_t* cur = NULL;
    const char* body;
    size_t original_len, body_len, semicolon = (size_t)-1u, k;
    size_t pattern_len, scale, pos = 0u;
    int negative, auto_minus = 0, render_ok;
    uint8_t inherited_p = 3u, inherited_s = 3u;
    sucs_ex_char_t decimal_cp, group_cp, minus_cp, percent_cp, per_mille_cp;
    const char* currency_symbol = NULL;
    const char* currency_name = NULL;
    const char* currency_display_code = NULL;

    if (out_len) *out_len = 0u;
    if (!locale || !value || !out || !pattern || !pattern[0])
        return SUTS_SLDF_ERR_INVALID_ARG;
    if (cap == 0u) return SUTS_SLDF_ERR_OVERFLOW;
    if (!sldf_locale_id_valid(locale)) return SUTS_SLDF_ERR_BAD_TAG;
    if (!num_core_anchor(locale)) return SUTS_SLDF_NOT_FOUND;
    if (!num_parse_decimal(value, &d)) return SUTS_SLDF_ERR_INVALID_ARG;
    digits_sys = num_find_system_with(locale, number_system, pred_digits, NULL);
    if (!digits_sys) return SUTS_SLDF_NOT_FOUND;

    if (currency_code) {
        cur = sldf_numbers_currency(locale, currency_code);
        currency_display_code = currency_code;
        currency_symbol = cur && cur->symbol ? cur->symbol : currency_code;
        currency_name = cur && cur->name ? cur->name : currency_symbol;
    }

    original_len = num_strlen(pattern);
    for (k = 0u; k < original_len; k++) {
        if (pattern[k] == ';') { semicolon = k; break; }
    }
    pattern_len = original_len;
    body = pattern;
    negative = d.negative;
    d.negative = 0;
    if (semicolon != (size_t)-1u) pattern_len = semicolon;
    body_len = pattern_len;
    if (negative && semicolon != (size_t)-1u) {
        body = pattern + semicolon + 1u;
        body_len = original_len - semicolon - 1u;
        pattern_len = body_len;
        auto_minus = 0;
    } else if (negative) auto_minus = 1;
    /* `body` always points at positive or negative body; `body_len` is its
     * selected length. */
    body_len = pattern_len;

    {
        num_pattern_t pp;
        uint8_t p = inherited_p, s = inherited_s;
        (void)sldf_numbers_grouping(locale, number_system, &p, &s);
        inherited_p = p; inherited_s = s;
        scale = num_parse_pattern_prefix(body, body_len, &pp,
                                         inherited_p, inherited_s) ?
                (size_t)pp.scale : 0u;
    }

    decimal_cp = num_get_cp(locale, number_system, FIELD_DECIMAL,
                            (sucs_ex_char_t)'.');
    group_cp = num_get_cp(locale, number_system, FIELD_GROUP,
                          (sucs_ex_char_t)',');
    minus_cp = num_get_cp(locale, number_system, FIELD_MINUS,
                          (sucs_ex_char_t)'-');
    percent_cp = num_get_cp(locale, number_system, FIELD_PERCENT,
                            (sucs_ex_char_t)'%');
    per_mille_cp = num_get_cp(locale, number_system, FIELD_PER_MILLE,
                              (sucs_ex_char_t)0x2030u);

    render_ok = num_render_pattern(out, cap, &pos, body, body_len, &d,
                                   auto_minus, scale, decimal_cp, group_cp,
                                   minus_cp, percent_cp, per_mille_cp,
                                   currency_display_code, currency_symbol,
                                   currency_name, inherited_p, inherited_s,
                                   digits_sys->digits, rounding_mode);
    if (out_len) *out_len = pos;
    if (!render_ok) return SUTS_SLDF_ERR_OVERFLOW;
    if (pos >= cap) return SUTS_SLDF_ERR_OVERFLOW;
    out[pos] = 0u;
    return SUTS_SLDF_OK;
}

/* ── Public formatting ─────────────────────────────────────────────── */

suts_sldf_status_t sldf_numbers_format_decimal_mode(
    const char* locale, const char* number_system, const char* value,
    sldf_number_rounding_mode_t mode,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    const char* pattern;
    if (!locale || !value || !out) return SUTS_SLDF_ERR_INVALID_ARG;
    if ((int)mode < 0 || (int)mode > (int)SUTS_SLDF_NUMBER_ROUND_UP)
        return SUTS_SLDF_ERR_INVALID_ARG;
    if (cap == 0u) return SUTS_SLDF_ERR_OVERFLOW;
    pattern = num_get_pattern(locale, number_system, PAT_DECIMAL);
    if (!pattern) return SUTS_SLDF_NOT_FOUND;
    return num_format_with_pattern(locale, number_system, value, pattern,
                                   NULL, (int)mode, out, cap, out_len);
}

suts_sldf_status_t sldf_numbers_format_decimal(
    const char* locale, const char* number_system, const char* value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    return sldf_numbers_format_decimal_mode(locale, number_system, value,
                                            SUTS_SLDF_NUMBER_ROUND_HALF_EVEN,
                                            out, cap, out_len);
}

static int num_mode_valid(sldf_number_rounding_mode_t mode)
{
    return (int)mode >= 0 && (int)mode <= (int)SUTS_SLDF_NUMBER_ROUND_UP;
}

suts_sldf_status_t sldf_numbers_format_percent_mode(
    const char* locale, const char* number_system, const char* value,
    sldf_number_rounding_mode_t mode,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    const char* pattern;
    if (!locale || !value || !out) return SUTS_SLDF_ERR_INVALID_ARG;
    if (!num_mode_valid(mode)) return SUTS_SLDF_ERR_INVALID_ARG;
    if (cap == 0u) return SUTS_SLDF_ERR_OVERFLOW;
    pattern = num_get_pattern(locale, number_system, PAT_PERCENT);
    if (!pattern) return SUTS_SLDF_NOT_FOUND;
    return num_format_with_pattern(locale, number_system, value, pattern,
                                   NULL, (int)mode, out, cap, out_len);
}

suts_sldf_status_t sldf_numbers_format_percent(
    const char* locale, const char* number_system, const char* value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    return sldf_numbers_format_percent_mode(
        locale, number_system, value, SUTS_SLDF_NUMBER_ROUND_HALF_EVEN, out,
        cap, out_len);
}

suts_sldf_status_t sldf_numbers_format_per_mille_mode(
    const char* locale, const char* number_system, const char* value,
    sldf_number_rounding_mode_t mode,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    const char* pattern;
    char patbuf[512];
    size_t len = 0u, i;
    if (!locale || !value || !out) return SUTS_SLDF_ERR_INVALID_ARG;
    if (!num_mode_valid(mode)) return SUTS_SLDF_ERR_INVALID_ARG;
    if (cap == 0u) return SUTS_SLDF_ERR_OVERFLOW;
    pattern = num_get_pattern(locale, number_system, PAT_DECIMAL);
    if (!pattern) return SUTS_SLDF_NOT_FOUND;
    while (pattern[len] && pattern[len] != ';') len++;
    if (len + 4u >= sizeof(patbuf)) return SUTS_SLDF_ERR_OVERFLOW;
    for (i = 0u; i < len; i++) patbuf[i] = pattern[i];
    patbuf[len++] = (char)0xE2;
    patbuf[len++] = (char)0x80;
    patbuf[len++] = (char)0xB0;
    patbuf[len] = '\0';
    return num_format_with_pattern(locale, number_system, value, patbuf,
                                   NULL, (int)mode, out, cap, out_len);
}

suts_sldf_status_t sldf_numbers_format_per_mille(
    const char* locale, const char* number_system, const char* value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    return sldf_numbers_format_per_mille_mode(
        locale, number_system, value, SUTS_SLDF_NUMBER_ROUND_HALF_EVEN, out,
        cap, out_len);
}

suts_sldf_status_t sldf_numbers_format_currency_mode(
    const char* locale, const char* number_system, const char* value,
    const char* currency_code, sldf_number_rounding_mode_t mode,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    const char* pattern;
    if (!locale || !value || !out || !currency_code)
        return SUTS_SLDF_ERR_INVALID_ARG;
    if (!num_mode_valid(mode)) return SUTS_SLDF_ERR_INVALID_ARG;
    if (cap == 0u) return SUTS_SLDF_ERR_OVERFLOW;
    pattern = num_get_pattern(locale, number_system, PAT_CURRENCY);
    if (!pattern) return SUTS_SLDF_NOT_FOUND;
    return num_format_with_pattern(locale, number_system, value, pattern,
                                   currency_code, (int)mode, out, cap,
                                   out_len);
}

suts_sldf_status_t sldf_numbers_format_currency(
    const char* locale, const char* number_system, const char* value,
    const char* currency_code, sucs_ex_char_t* out, size_t cap,
    size_t* out_len)
{
    return sldf_numbers_format_currency_mode(
        locale, number_system, value, currency_code,
        SUTS_SLDF_NUMBER_ROUND_HALF_EVEN, out, cap, out_len);
}

suts_sldf_status_t sldf_numbers_format_currency_accounting_mode(
    const char* locale, const char* number_system, const char* value,
    const char* currency_code, sldf_number_rounding_mode_t mode,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    const char* pattern;
    if (!locale || !value || !out || !currency_code)
        return SUTS_SLDF_ERR_INVALID_ARG;
    if (!num_mode_valid(mode)) return SUTS_SLDF_ERR_INVALID_ARG;
    if (cap == 0u) return SUTS_SLDF_ERR_OVERFLOW;
    pattern = num_get_pattern(locale, number_system, PAT_CURRENCY_ACCOUNTING);
    if (!pattern)
        pattern = num_get_pattern(locale, number_system, PAT_CURRENCY);
    if (!pattern) return SUTS_SLDF_NOT_FOUND;
    return num_format_with_pattern(locale, number_system, value, pattern,
                                   currency_code, (int)mode, out, cap,
                                   out_len);
}

suts_sldf_status_t sldf_numbers_format_currency_accounting(
    const char* locale, const char* number_system, const char* value,
    const char* currency_code, sucs_ex_char_t* out, size_t cap,
    size_t* out_len)
{
    return sldf_numbers_format_currency_accounting_mode(
        locale, number_system, value, currency_code,
        SUTS_SLDF_NUMBER_ROUND_HALF_EVEN, out, cap, out_len);
}

static int num_special_common(const char* locale, const char* number_system,
                              sucs_ex_char_t* out, size_t cap,
                              suts_sldf_status_t* status)
{
    if (!locale || !out) { *status=SUTS_SLDF_ERR_INVALID_ARG;return 0; }
    if (cap == 0u) { *status=SUTS_SLDF_ERR_OVERFLOW;return 0; }
    if (!sldf_locale_id_valid(locale)) { *status=SUTS_SLDF_ERR_BAD_TAG;return 0; }
    if (!num_core_anchor(locale)) { *status=SUTS_SLDF_NOT_FOUND;return 0; }
    if (!num_find_system_with(locale,number_system,pred_digits,NULL)) { *status=SUTS_SLDF_NOT_FOUND;return 0; }
    *status=SUTS_SLDF_OK;return 1;
}

suts_sldf_status_t sldf_numbers_format_infinity(
    const char* locale, const char* number_system,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    suts_sldf_status_t st;
    field_ctx_t ctx;
    if(!num_special_common(locale,number_system,out,cap,&st))return st;
    ctx.field=FIELD_INFINITY;
    if(!num_find_system_with(locale,number_system,pred_field,&ctx))return SUTS_SLDF_NOT_FOUND;
    if(cap<2u)return SUTS_SLDF_ERR_OVERFLOW;
    out[0]=sldf_numbers_infinity(locale,number_system);out[1]=0u;
    if(out_len)*out_len=1u;
    return SUTS_SLDF_OK;
}

suts_sldf_status_t sldf_numbers_format_infinity_signed(
    const char* locale, const char* number_system, int negative,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    suts_sldf_status_t st;
    field_ctx_t ctx;
    if (!negative)
        return sldf_numbers_format_infinity(locale, number_system, out, cap, out_len);
    if(!num_special_common(locale,number_system,out,cap,&st))return st;
    ctx.field=FIELD_INFINITY;
    if(!num_find_system_with(locale,number_system,pred_field,&ctx))return SUTS_SLDF_NOT_FOUND;
    if(cap<3u)return SUTS_SLDF_ERR_OVERFLOW;
    out[0]=sldf_numbers_minus_sign(locale,number_system);
    out[1]=sldf_numbers_infinity(locale,number_system);
    out[2]=0u;
    if(out_len)*out_len=2u;
    return SUTS_SLDF_OK;
}

static size_t num_utf8_codepoint_count(const char* s)
{
    size_t i=0u,n=0u,used=0u;sucs_ex_char_t cp;if(!s)return 0u;
    while(s[i]){if(!num_utf8_get(s+i,&used,&cp))return 0u;i+=used;n++;}return n;
}

suts_sldf_status_t sldf_numbers_format_nan(
    const char* locale, const char* number_system,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    suts_sldf_status_t st;const char* nan;size_t n,pos=0u;
    if(!num_special_common(locale,number_system,out,cap,&st))return st;
    nan=sldf_numbers_nan(locale,number_system);if(!nan||!nan[0])return SUTS_SLDF_NOT_FOUND;
    n=num_utf8_codepoint_count(nan);if(!n)return SUTS_SLDF_ERR_INVALID_DATA;
    if(cap<n+1u)return SUTS_SLDF_ERR_OVERFLOW;
    if(!num_emit_utf8(out,cap,&pos,nan))return SUTS_SLDF_ERR_OVERFLOW;
    out[pos]=0u;if(out_len)*out_len=pos;return SUTS_SLDF_OK;
}

suts_sldf_status_t sldf_numbers_format_integer(
    const char* locale, const char* number_system, long long value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    char buf[32];
    size_t pos = 0u;
    unsigned long long magnitude;
    char reversed[32];
    size_t n = 0u;
    if (!locale || !out) return SUTS_SLDF_ERR_INVALID_ARG;
    if (cap == 0u) return SUTS_SLDF_ERR_OVERFLOW;
    if (value < 0) {
        buf[pos++] = '-';
        magnitude = (unsigned long long)(-(value + 1LL)) + 1ull;
    } else magnitude = (unsigned long long)value;
    if (magnitude == 0ull) reversed[n++] = '0';
    while (magnitude > 0ull && n < sizeof(reversed)) {
        reversed[n++] = (char)('0' + (int)(magnitude % 10ull));
        magnitude /= 10ull;
    }
    while (n > 0u) buf[pos++] = reversed[--n];
    buf[pos] = '\0';
    return sldf_numbers_format_decimal(locale, number_system, buf,
                                       out, cap, out_len);
}

/* ── Scientific formatting (basic CLDR `E0` family) ────────────────── */

static char num_combined_digit(const num_decimal_t* d, size_t k)
{
    if (k < d->int_len) return d->int_digits[k];
    k -= d->int_len;
    return k < d->frac_len ? d->frac_digits[k] : '0';
}

static char num_sci_digit(const num_decimal_t* d, size_t first, size_t rel,
                          int round_up, size_t carry_rel, int carry_all)
{
    char c;
    if (!round_up) return num_combined_digit(d, first + rel);
    if (carry_all) return rel == 0u ? '1' : '0';
    c = num_combined_digit(d, first + rel);
    if (rel == carry_rel) return (char)(c + 1);
    if (rel > carry_rel) return '0';
    return c;
}

suts_sldf_status_t sldf_numbers_format_scientific(
    const char* locale, const char* number_system, const char* value,
    sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    num_decimal_t d;
    const char* pattern;
    size_t e_pos = 0u, pattern_len, original_point, combined_len, first;
    size_t int_digits_required = 1u, min_frac = 0u, max_frac = 0u;
    size_t fraction_len = 0u, source_available, k, pos = 0u;
    int exponent, exponent_negative, exponent_min_digits = 1, exponent_plus = 0;
    int ok = 1, value_zero;
    unsigned long exponent_abs;
    char exponent_digits[32];
    size_t exponent_digits_len = 0u;
    num_pattern_t mantissa;
    sucs_ex_char_t decimal_cp, minus_cp;
    const sldf_number_system_t* digits_sys;

    if (out_len) *out_len = 0u;
    if (!locale || !value || !out) return SUTS_SLDF_ERR_INVALID_ARG;
    if (cap == 0u) return SUTS_SLDF_ERR_OVERFLOW;
    if (!sldf_locale_id_valid(locale)) return SUTS_SLDF_ERR_BAD_TAG;
    if (!num_core_anchor(locale)) return SUTS_SLDF_NOT_FOUND;
    if (!num_parse_decimal(value, &d)) return SUTS_SLDF_ERR_INVALID_ARG;
    digits_sys = num_find_system_with(locale, number_system, pred_digits, NULL);
    if (!digits_sys) return SUTS_SLDF_NOT_FOUND;
    pattern = num_get_pattern(locale, number_system, PAT_SCIENTIFIC);
    if (!pattern) return SUTS_SLDF_NOT_FOUND;

    pattern_len = num_strlen(pattern);
    for (k = 0u; k < pattern_len; k++) {
        if (pattern[k] == 'E' || pattern[k] == 'e') { e_pos = k; break; }
    }
    if (e_pos == 0u) e_pos = pattern_len;
    if (num_parse_pattern_prefix(pattern, e_pos, &mantissa, 3u, 3u)) {
        if (mantissa.min_int > 0u) int_digits_required = mantissa.min_int;
        min_frac = mantissa.min_frac;
        max_frac = mantissa.max_frac;
    }
    /* Exponent syntax after E: optional +, optional -, then `0`s. */
    {
        size_t j = e_pos < pattern_len ? e_pos + 1u : pattern_len;
        size_t zeros = 0u;
        if (j < pattern_len && pattern[j] == '+') { exponent_plus = 1; j++; }
        else if (j < pattern_len && pattern[j] == '-') j++;
        while (j < pattern_len && pattern[j] == '0') { zeros++; j++; }
        if (zeros > 0u) exponent_min_digits = (int)zeros;
    }

    original_point = d.int_len;
    combined_len = d.int_len + d.frac_len;
    first = combined_len;
    value_zero = 1;
    for (k = 0u; k < combined_len; k++) {
        if (num_combined_digit(&d, k) != '0') { first = k; value_zero = 0; break; }
    }

    if (d.negative) ok &= num_emit(out, cap, &pos,
                                   num_get_cp(locale, number_system, FIELD_MINUS,
                                              (sucs_ex_char_t)'-'));
    minus_cp = num_get_cp(locale, number_system, FIELD_MINUS,
                          (sucs_ex_char_t)'-');
    (void)minus_cp;
    decimal_cp = num_get_cp(locale, number_system, FIELD_DECIMAL,
                            (sucs_ex_char_t)'.');

    /* `num_emit_ascii_num` receives `digits_sys->digits`, but SLDF generated
     * digits are SUCS outputs. We render significant source digits directly,
     * translating ASCII source digits through inherited digit output. */
    if (value_zero) {
        ok &= num_emit(out, cap, &pos, digits_sys->digits[0]);
        if (min_frac > 0u || (max_frac > 0u && min_frac > 0u)) { /* none */ }
        if (min_frac > 0u) {
            ok &= num_emit(out, cap, &pos, decimal_cp);
            for (k = 0u; k < min_frac; k++)
                ok &= num_emit(out, cap, &pos, digits_sys->digits[0]);
        }
        ok &= num_emit(out, cap, &pos, (sucs_ex_char_t)'E');
        ok &= num_emit(out, cap, &pos, digits_sys->digits[0]);
        if (out_len) *out_len = pos;
        if (!ok || pos + 1u > cap) return SUTS_SLDF_ERR_OVERFLOW;
        out[pos] = 0u;
        return SUTS_SLDF_OK;
    }

    /* Mantissa rounding: half-even on exact significant source digits when
     * fraction digits exceed pattern max_frac. */
    int sci_up = 0, sci_carry_all = 0;
    size_t sci_carry_rel = 0u;
    int sci_rounding = 0;
    {
        size_t sci_retained = int_digits_required + max_frac;
        size_t sci_avail = combined_len - first > int_digits_required ?
                           combined_len - first - int_digits_required : 0u;
        if (sci_avail > max_frac) {
            size_t disc_rel = sci_retained;
            char firstd = first + disc_rel < combined_len ?
                          num_combined_digit(&d, first + disc_rel) : '0';
            sci_rounding = 1;
            if (firstd > '5') {
                sci_up = 1;
            } else if (firstd == '5') {
                size_t p;
                int any_nonzero = 0;
                for (p = disc_rel + 1u; first + p < combined_len; p++) {
                    if (num_combined_digit(&d, first + p) != '0') { any_nonzero = 1; break; }
                }
                if (any_nonzero) {
                    sci_up = 1;
                } else {
                    char last = sci_retained > 0u ?
                                num_combined_digit(&d, first + sci_retained - 1u) : '0';
                    if (((last - '0') & 1) != 0) sci_up = 1;
                }
            }
            if (sci_up) {
                size_t p;
                int found = 0;
                for (p = sci_retained; p > 0u; p--) {
                    if (num_combined_digit(&d, first + p - 1u) != '9') {
                        sci_carry_rel = p - 1u; found = 1; break;
                    }
                }
                if (!found) sci_carry_all = 1;
            }
        }
    }

    /* Integer/fraction source digits are rendered using inherited `digits`.
     * `num_combined_digit` returns ASCII source; translate `c - '0'`. */
    for (k = 0u; k < int_digits_required; k++) {
        char c = num_sci_digit(&d, first, k, sci_up, sci_carry_rel, sci_carry_all);
        int digit = (c >= '0' && c <= '9') ? (int)(c - '0') : 0;
        ok &= num_emit(out, cap, &pos, digits_sys->digits[digit]);
    }
    source_available = combined_len - first;
    if (max_frac == 0u && min_frac == 0u) fraction_len = 0u;
    else {
        size_t fraction_available = source_available > int_digits_required ?
                                    source_available - int_digits_required : 0u;
        size_t cap_fraction = max_frac ? max_frac : fraction_available;
        fraction_len = sci_rounding ? max_frac : fraction_available;
        if (fraction_len > cap_fraction) fraction_len = cap_fraction;
        if (fraction_len < min_frac) fraction_len = min_frac;
        while (fraction_len > min_frac) {
            char c = num_sci_digit(&d, first,
                                   int_digits_required + fraction_len - 1u,
                                   sci_up, sci_carry_rel, sci_carry_all);
            if (c != '0') break;
            fraction_len--;
        }
    }
    if (fraction_len > 0u) {
        ok &= num_emit(out, cap, &pos, decimal_cp);
        for (k = 0u; k < fraction_len; k++) {
            char c = num_sci_digit(&d, first, int_digits_required + k, sci_up,
                                   sci_carry_rel, sci_carry_all);
            int digit = (c >= '0' && c <= '9') ? (int)(c - '0') : 0;
            ok &= num_emit(out, cap, &pos, digits_sys->digits[digit]);
        }
    }

    /* exponent = original_point - first - 1 - (int_digits_required - 1) */
    exponent = (int)original_point - (int)first - (int)int_digits_required;
    if (sci_carry_all) exponent++;
    exponent_negative = exponent < 0;
    exponent_abs = exponent_negative ? (unsigned long)(-exponent) :
                                      (unsigned long)exponent;
    if (exponent_abs == 0ul) exponent_digits[exponent_digits_len++] = '0';
    while (exponent_abs > 0ul) {
        exponent_digits[exponent_digits_len++] =
            (char)('0' + (int)(exponent_abs % 10ul));
        exponent_abs /= 10ul;
    }
    while ((int)exponent_digits_len < exponent_min_digits)
        exponent_digits[exponent_digits_len++] = '0';

    ok &= num_emit(out, cap, &pos, (sucs_ex_char_t)'E');
    if (exponent_negative) ok &= num_emit(out, cap, &pos, (sucs_ex_char_t)'-');
    else if (exponent_plus) ok &= num_emit(out, cap, &pos, (sucs_ex_char_t)'+');
    /* Reverse exponent digits in place. */
    for (k = 0u; k < exponent_digits_len / 2u; k++) {
        char tmp = exponent_digits[k];
        exponent_digits[k] = exponent_digits[exponent_digits_len - 1u - k];
        exponent_digits[exponent_digits_len - 1u - k] = tmp;
    }
    for (k = 0u; k < exponent_digits_len; k++) {
        int digit = (exponent_digits[k] >= '0' && exponent_digits[k] <= '9') ?
                    (int)(exponent_digits[k] - '0') : 0;
        ok &= num_emit(out, cap, &pos, digits_sys->digits[digit]);
    }

    if (out_len) *out_len = pos;
    if (!ok || pos + 1u > cap) return SUTS_SLDF_ERR_OVERFLOW;
    out[pos] = 0u;
    return SUTS_SLDF_OK;
}

/* ── Plural selection ──────────────────────────────────────────────── */

typedef struct { const char* digits; size_t len; int any; } num_int_parts_t;

static int num_parse_integer_abs(const char* value, num_int_parts_t* out)
{
    const char* p = value;
    size_t k;
    if (!value || !out) return 0;
    if (*p == '-' || *p == '+') p++;
    if (!num_digit(*p)) return 0;
    out->digits = p;
    while (num_digit(*p)) p++;
    if (*p != '\0') return 0;
    out->len = num_strlen(out->digits);
    /* out->len includes following NUL only if no trailing; compute explicitly. */
    out->len = 0u;
    while (num_digit(out->digits[out->len])) out->len++;
    out->any = 0;
    for (k = 0u; k < out->len; k++)
        if (out->digits[k] != '0') out->any = 1;
    return 1;
}

static size_t num_trim_leading_zeros(const char* s, size_t len)
{
    size_t n = 0u;
    while (n + 1u < len && s[n] == '0') n++;
    return n;
}

static int num_integer_eq_abs(const char* value, const char* expected)
{
    num_int_parts_t a;
    size_t aoff, a_remaining, e_len = num_strlen(expected), k;
    if (!num_parse_integer_abs(value, &a)) return 0;
    aoff = num_trim_leading_zeros(a.digits, a.len);
    a_remaining = a.len - aoff;
    if (a_remaining != e_len) return 0;
    for (k = 0u; k < e_len; k++)
        if (a.digits[aoff + k] != expected[k]) return 0;
    return 1;
}

static unsigned long num_integer_mod(const num_int_parts_t* a, unsigned long mod)
{
    size_t i, off = num_trim_leading_zeros(a->digits, a->len);
    unsigned long rem = 0ul;
    for (i = off; i < a->len; i++)
        rem = (rem * 10ul + (unsigned long)(a->digits[i] - '0')) % mod;
    return rem;
}

sldf_number_plural_category_t sldf_numbers_plural(const char* locale,
                                                  const char* value)
{
    sldf_locale_id_t id;
    const char* lang;
    num_int_parts_t parts;
    unsigned long n100, n10;
    if (!locale || !value) return SUTS_SLDF_NUMBER_PLURAL_OTHER;
    if (!num_parse_integer_abs(value, &parts)) return SUTS_SLDF_NUMBER_PLURAL_OTHER;
    if (sldf_locale_id_parse(locale, &id) != SUTS_SLDF_OK)
        return SUTS_SLDF_NUMBER_PLURAL_OTHER;
    lang = id.language;

    /* Zero is a CLDR category only for selected languages; check before the
     * common `one` tests. */
    if (num_integer_eq_abs(value, "0")) {
        if (num_ieq(lang, "ar")) return SUTS_SLDF_NUMBER_PLURAL_ZERO;
        /* Other shipped languages return OTHER. */
    }

    if (num_ieq(lang, "fr")) {
        if (num_integer_eq_abs(value, "0") || num_integer_eq_abs(value, "1"))
            return SUTS_SLDF_NUMBER_PLURAL_ONE;
        return SUTS_SLDF_NUMBER_PLURAL_OTHER;
    }
    if (num_ieq(lang, "ar")) {
        if (num_integer_eq_abs(value, "1")) return SUTS_SLDF_NUMBER_PLURAL_ONE;
        if (num_integer_eq_abs(value, "2")) return SUTS_SLDF_NUMBER_PLURAL_TWO;
        n100 = num_integer_mod(&parts, 100ul);
        if (n100 >= 3ul && n100 <= 10ul) return SUTS_SLDF_NUMBER_PLURAL_FEW;
        if (n100 >= 11ul && n100 <= 99ul) return SUTS_SLDF_NUMBER_PLURAL_MANY;
        return SUTS_SLDF_NUMBER_PLURAL_OTHER;
    }
    if (num_ieq(lang, "ru")) {
        n10 = num_integer_mod(&parts, 10ul);
        n100 = num_integer_mod(&parts, 100ul);
        if (n10 == 1ul && n100 != 11ul) return SUTS_SLDF_NUMBER_PLURAL_ONE;
        if (n10 >= 2ul && n10 <= 4ul && !(n100 >= 12ul && n100 <= 14ul))
            return SUTS_SLDF_NUMBER_PLURAL_FEW;
        if (n10 == 0ul || (n10 >= 5ul && n10 <= 9ul) ||
            (n100 >= 11ul && n100 <= 14ul))
            return SUTS_SLDF_NUMBER_PLURAL_MANY;
        return SUTS_SLDF_NUMBER_PLURAL_OTHER;
    }
    /* Japanese, Chinese, Korean, Thai, etc. use OTHER for integer 1 unless a
     * specific rule above applies. */
    if (num_ieq(lang, "ja") || num_ieq(lang, "zh") || num_ieq(lang, "ko") ||
        num_ieq(lang, "th")) return SUTS_SLDF_NUMBER_PLURAL_OTHER;
    if (num_integer_eq_abs(value, "1")) return SUTS_SLDF_NUMBER_PLURAL_ONE;
    return SUTS_SLDF_NUMBER_PLURAL_OTHER;
}

/* ── Consistency checking ──────────────────────────────────────────── */

suts_sldf_status_t sldf_numbers_registry_validate(
    sldf_number_validation_t* out)
{
    const sldf_numbers_generated_t* g = &suts_sldf_numbers_generated;
    size_t i = 0u, slots_used = 0u;
    if (out) {
        out->code = SUTS_SLDF_NUMBERS_VALID_OK;
        out->record = (size_t)-1; out->detail = (size_t)-1;
        out->message = "ok";
    }
    if (!g->records || !g->record_count)
        goto bad_record;
    if (!g->index || !g->index_size ||
        (g->index_size & (g->index_size - 1u)) != 0u)
        goto bad_index;

    for (i = 0u; i < g->record_count; i++) {
        const sldf_number_record_t* r = &g->records[i];
        size_t s;
        if (!r->tag || !num_probe(r->tag)) goto bad_tag;
        if (i > 0u && num_strcmp(g->records[i - 1u].tag, r->tag) >= 0)
            goto bad_tag;
        for (s = 0u; s < r->system_count; s++) {
            const sldf_number_system_t* sys = &r->systems[s];
            if (!sys->id || !sys->id[0]) goto bad_system;
            if (s > 0u && num_strcmp(r->systems[s - 1u].id, sys->id) >= 0)
                goto bad_system;
            if (sys->kind != SUTS_SLDF_NUMBER_SYSTEM_NUMERIC) goto bad_system;
            if (sys->has_digits > 1u || sys->has_decimal > 1u ||
                sys->has_group > 1u || sys->has_plus > 1u ||
                sys->has_minus > 1u || sys->has_percent > 1u ||
                sys->has_per_mille > 1u || sys->has_infinity > 1u)
                goto bad_symbol;
            if (sys->has_grouping > 1u ||
                (sys->has_grouping &&
                 (!sys->grouping_primary || !sys->grouping_secondary)))
                goto bad_grouping;
            /* Pattern checks (presence only; renderer handles generated data). */
            if (sys->decimal_pattern && !sys->decimal_pattern[0]) goto bad_pattern;
            if (sys->percent_pattern && !sys->percent_pattern[0]) goto bad_pattern;
            if (sys->scientific_pattern && !sys->scientific_pattern[0]) goto bad_pattern;
            if (sys->currency_pattern && !sys->currency_pattern[0]) goto bad_pattern;
            if (sys->currency_accounting_pattern &&
                !sys->currency_accounting_pattern[0]) goto bad_pattern;
        }
        if (r->system_count && !r->systems) goto bad_system;
        for (s = 0u; s < r->currency_count; s++) {
            const sldf_number_currency_t* cur = &r->currencies[s];
            if (!cur->code || !cur->code[0] || !cur->symbol || !cur->name)
                goto bad_currency;
            if (s > 0u && num_strcmp(r->currencies[s - 1u].code, cur->code) >= 0)
                goto bad_currency;
        }
        if (r->currency_count && !r->currencies) goto bad_currency;
    }
    for (i = 0u; i < g->index_size; i++) {
        uint16_t v = g->index[i];
        if (v != NUM_INDEX_EMPTY) {
            if ((size_t)v >= g->record_count) goto bad_index;
            slots_used++;
        }
    }
    if (slots_used != g->record_count) goto bad_index;
    return SUTS_SLDF_OK;

bad_record:
    if (out) { out->code=SUTS_SLDF_NUMBERS_VALID_BAD_RECORD; out->record=i; out->message="bad record"; }
    return SUTS_SLDF_ERR_INVALID_DATA;
bad_tag:
    if (out) { out->code=SUTS_SLDF_NUMBERS_VALID_BAD_TAG; out->record=i; out->message="bad tag"; }
    return SUTS_SLDF_ERR_INVALID_DATA;
bad_system:
    if (out) { out->code=SUTS_SLDF_NUMBERS_VALID_BAD_SYSTEM; out->record=i; out->message="bad system"; }
    return SUTS_SLDF_ERR_INVALID_DATA;
bad_symbol:
    if (out) { out->code=SUTS_SLDF_NUMBERS_VALID_BAD_SYMBOL; out->record=i; out->message="bad symbol"; }
    return SUTS_SLDF_ERR_INVALID_DATA;
bad_pattern:
    if (out) { out->code=SUTS_SLDF_NUMBERS_VALID_BAD_PATTERN; out->record=i; out->message="bad pattern"; }
    return SUTS_SLDF_ERR_INVALID_DATA;
bad_grouping:
    if (out) { out->code=SUTS_SLDF_NUMBERS_VALID_BAD_GROUPING; out->record=i; out->message="bad grouping"; }
    return SUTS_SLDF_ERR_INVALID_DATA;
bad_currency:
    if (out) { out->code=SUTS_SLDF_NUMBERS_VALID_BAD_CURRENCY; out->record=i; out->message="bad currency"; }
    return SUTS_SLDF_ERR_INVALID_DATA;
bad_index:
    if (out) { out->code=SUTS_SLDF_NUMBERS_VALID_BAD_INDEX; out->record=i; out->message="bad index"; }
    return SUTS_SLDF_ERR_INVALID_DATA;
}
