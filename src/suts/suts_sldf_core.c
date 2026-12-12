/* SUTS-003 — System Locale Data & Formatting (SLDF)
 *
 * Phase 1 — Core locale identity, inheritance, matching, and registration.
 *
 * Reference implementation of the Core portion of docs/suts/SUTS-003-sldf.md.
 * The immutable record table and FNV-1a index are produced offline by
 * tools/sldf_xmlc.c from the XML datasets in data/sldf/core and compiled in
 * through src/suts/generated/suts_sldf_core_data.c. This translation unit is
 * freestanding C99 and performs no allocation, no XML parsing, and no file
 * access.
 */

#include "suts/suts_sldf_core.h"
#include "generated/suts_sldf_core_data.h"

/* Largest canonical tag, including the terminating NUL. */
#define SLDF_CORE_TAG_BUF (SUTS_SLDF_CORE_MAX_TAG_LEN + 1u)
#define SLDF_CORE_INDEX_EMPTY ((uint16_t)0xFFFFu)

/* ── Small freestanding string helpers ─────────────────────────────── */

static int core_streq(const char* a, const char* b)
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

static int core_strcmp(const char* a, const char* b)
{
    size_t i = 0u;
    if (!a || !b)
        return a ? 1 : (b ? -1 : 0);
    while (a[i] && b[i] && a[i] == b[i])
        i++;
    return (int)(unsigned char)a[i] - (int)(unsigned char)b[i];
}

static int core_ieq_ascii(const char* a, const char* b)
{
    size_t i = 0u;
    if (!a || !b)
        return 0;
    for (;;) {
        char ca = a[i];
        char cb = b[i];
        if (ca >= 'A' && ca <= 'Z') ca = (char)(ca - 'A' + 'a');
        if (cb >= 'A' && cb <= 'Z') cb = (char)(cb - 'A' + 'a');
        if (ca != cb)
            return 0;
        if (!ca)
            return 1;
        i++;
    }
}

static int core_alpha(char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

static int core_digit(char c)
{
    return c >= '0' && c <= '9';
}

static int core_alnum(char c)
{
    return core_alpha(c) || core_digit(c);
}

static char core_lower(char c)
{
    return (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
}

static char core_upper(char c)
{
    return (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c;
}

static int core_all_alpha(const char* s, size_t n)
{
    size_t i;
    for (i = 0u; i < n; i++)
        if (!core_alpha(s[i]))
            return 0;
    return 1;
}

static int core_all_digit(const char* s, size_t n)
{
    size_t i;
    for (i = 0u; i < n; i++)
        if (!core_digit(s[i]))
            return 0;
    return 1;
}

static int core_all_alnum(const char* s, size_t n)
{
    size_t i;
    for (i = 0u; i < n; i++)
        if (!core_alnum(s[i]))
            return 0;
    return 1;
}

static void core_zero(void* p, size_t n)
{
    unsigned char* b = (unsigned char*)p;
    size_t i;
    for (i = 0u; i < n; i++)
        b[i] = 0u;
}

static int core_copy(char* dst, size_t cap, const char* src)
{
    size_t i = 0u;
    if (!dst || !cap || !src)
        return 0;
    while (src[i]) {
        if (i + 1u >= cap)
            return 0;
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
    return 1;
}

static void core_copy_lower(char* dst, const char* src, size_t n)
{
    size_t i;
    for (i = 0u; i < n; i++)
        dst[i] = core_lower(src[i]);
    dst[n] = '\0';
}

static void core_copy_title(char* dst, const char* src, size_t n)
{
    size_t i;
    for (i = 0u; i < n; i++)
        dst[i] = (i == 0u) ? core_upper(src[i]) : core_lower(src[i]);
    dst[n] = '\0';
}

static void core_copy_upper(char* dst, const char* src, size_t n)
{
    size_t i;
    for (i = 0u; i < n; i++)
        dst[i] = core_upper(src[i]);
    dst[n] = '\0';
}

static int core_variant_ok(const char* s, size_t n)
{
    if (n >= 5u && n <= 8u)
        return core_all_alnum(s, n);
    if (n == 4u && core_digit(s[0]))
        return core_all_alnum(s, n);
    return 0;
}

static void core_sort_variants(char variants[SUTS_SLDF_CORE_MAX_VARIANTS]
                                          [SUTS_SLDF_CORE_MAX_VARIANT_LEN + 1u],
                               uint8_t count)
{
    uint8_t i;
    for (i = 1u; i < count; i++) {
        char key[SUTS_SLDF_CORE_MAX_VARIANT_LEN + 1u];
        uint8_t j = i;
        size_t k;
        for (k = 0u; k <= SUTS_SLDF_CORE_MAX_VARIANT_LEN; k++)
            key[k] = variants[i][k];
        while (j > 0u) {
            size_t m = 0u;
            int greater = 0;
            while (variants[j - 1u][m] && key[m] &&
                   variants[j - 1u][m] == key[m])
                m++;
            greater = (unsigned char)variants[j - 1u][m] >
                      (unsigned char)key[m];
            if (!greater)
                break;
            for (k = 0u; k <= SUTS_SLDF_CORE_MAX_VARIANT_LEN; k++)
                variants[j][k] = variants[j - 1u][k];
            j--;
        }
        for (k = 0u; k <= SUTS_SLDF_CORE_MAX_VARIANT_LEN; k++)
            variants[j][k] = key[k];
    }
}

/* ── Locale identifier parsing and formatting ──────────────────────── */

static suts_sldf_status_t core_parse_id(const char* tag, sldf_locale_id_t* out)
{
    const char* parts[8];
    size_t lens[8];
    size_t n = 0u;
    size_t i;
    size_t total = 0u;
    const char* s;

    if (!tag || !out)
        return SUTS_SLDF_ERR_INVALID_ARG;
    core_zero(out, sizeof(*out));
    if (!tag[0])
        return SUTS_SLDF_ERR_BAD_TAG;

    if (core_ieq_ascii(tag, "root")) {
        out->is_root = 1u;
        return SUTS_SLDF_OK;
    }

    s = tag;
    for (;;) {
        const char* dash = s;
        size_t len;
        while (*dash && *dash != '-')
            dash++;
        len = (size_t)(dash - s);
        if (len == 0u || n >= (sizeof(parts) / sizeof(parts[0])))
            return SUTS_SLDF_ERR_BAD_TAG;
        total += len;
        if (total > SUTS_SLDF_CORE_MAX_TAG_LEN - 1u)
            return SUTS_SLDF_ERR_BAD_TAG;
        parts[n] = s;
        lens[n] = len;
        n++;
        if (!*dash)
            break;
        total++; /* hyphen */
        s = dash + 1;
    }

    if (lens[0] < 2u || lens[0] > SUTS_SLDF_CORE_MAX_LANGUAGE_LEN ||
        !core_all_alpha(parts[0], lens[0]))
        return SUTS_SLDF_ERR_BAD_TAG;
    core_copy_lower(out->language, parts[0], lens[0]);

    i = 1u;
    if (i < n && lens[i] == SUTS_SLDF_CORE_MAX_SCRIPT_LEN &&
        core_all_alpha(parts[i], lens[i])) {
        core_copy_title(out->script, parts[i], lens[i]);
        i++;
    }

    if (i < n &&
        ((lens[i] == 2u && core_all_alpha(parts[i], lens[i])) ||
         (lens[i] == 3u && core_all_digit(parts[i], lens[i])))) {
        core_copy_upper(out->territory, parts[i], lens[i]);
        i++;
    }

    for (; i < n; i++) {
        uint8_t v;
        if (!core_variant_ok(parts[i], lens[i]))
            return SUTS_SLDF_ERR_BAD_TAG;
        if (out->variant_count >= SUTS_SLDF_CORE_MAX_VARIANTS)
            return SUTS_SLDF_ERR_BAD_TAG;
        v = out->variant_count;
        core_copy_lower(out->variants[v], parts[i], lens[i]);
        out->variant_count++;
    }

    core_sort_variants(out->variants, out->variant_count);
    for (i = 1u; i < out->variant_count; i++) {
        if (core_streq(out->variants[i - 1u], out->variants[i]))
            return SUTS_SLDF_ERR_BAD_TAG;
    }
    return SUTS_SLDF_OK;
}

bool sldf_locale_id_valid(const char* tag)
{
    sldf_locale_id_t id;
    return core_parse_id(tag, &id) == SUTS_SLDF_OK;
}

suts_sldf_status_t sldf_locale_id_parse(const char* tag, sldf_locale_id_t* out)
{
    return core_parse_id(tag, out);
}

static int core_append(char* buf, size_t cap, size_t* o, const char* s)
{
    size_t i = 0u;
    while (s[i]) {
        if (*o + 1u >= cap)
            return 0;
        buf[*o] = s[i];
        (*o)++;
        i++;
    }
    buf[*o] = '\0';
    return 1;
}

suts_sldf_status_t sldf_locale_id_format(const sldf_locale_id_t* id,
                                          char* out, size_t cap)
{
    char tmp[SLDF_CORE_TAG_BUF];
    size_t o = 0u;
    uint8_t i;

    if (!id || !out)
        return SUTS_SLDF_ERR_INVALID_ARG;
    if (cap == 0u)
        return SUTS_SLDF_ERR_OVERFLOW;

    if (id->is_root) {
        if (!core_copy(out, cap, "root"))
            return SUTS_SLDF_ERR_OVERFLOW;
        return SUTS_SLDF_OK;
    }

    if (!id->language[0] || id->variant_count > SUTS_SLDF_CORE_MAX_VARIANTS)
        return SUTS_SLDF_ERR_BAD_TAG;

    tmp[0] = '\0';
    if (!core_append(tmp, sizeof(tmp), &o, id->language))
        return SUTS_SLDF_ERR_OVERFLOW;
    if (id->script[0]) {
        if (!core_append(tmp, sizeof(tmp), &o, "-") ||
            !core_append(tmp, sizeof(tmp), &o, id->script))
            return SUTS_SLDF_ERR_OVERFLOW;
    }
    if (id->territory[0]) {
        if (!core_append(tmp, sizeof(tmp), &o, "-") ||
            !core_append(tmp, sizeof(tmp), &o, id->territory))
            return SUTS_SLDF_ERR_OVERFLOW;
    }
    for (i = 0u; i < id->variant_count; i++) {
        if (!core_append(tmp, sizeof(tmp), &o, "-") ||
            !core_append(tmp, sizeof(tmp), &o, id->variants[i]))
            return SUTS_SLDF_ERR_OVERFLOW;
    }
    if (!core_copy(out, cap, tmp))
        return SUTS_SLDF_ERR_OVERFLOW;
    return SUTS_SLDF_OK;
}

/* ── Generated registry probe ──────────────────────────────────────── */

static uint32_t core_hash(const char* s)
{
    uint32_t h = SUTS_SLDF_FNV_OFFSET_BASIS;
    while (s && *s) {
        h ^= (uint8_t)*s++;
        h *= SUTS_SLDF_FNV_PRIME;
    }
    return h;
}

static int core_record_has_key(const sldf_locale_record_t* rec, const char* key)
{
    uint8_t a;
    if (core_streq(rec->tag, key))
        return 1;
    for (a = 0u; a < rec->alias_count; a++) {
        if (rec->aliases && core_streq(rec->aliases[a], key))
            return 1;
    }
    return 0;
}

/* Probe the generated index with an already-canonical key. Returns a record
 * index, or -1 on a miss or a malformed/short index. */
static int core_probe_canonical(const char* key)
{
    const sldf_core_generated_t* g = &suts_sldf_core_generated;
    uint32_t mask;
    uint32_t h;
    uint32_t start;

    if (!key || !g->records || !g->index || g->index_size == 0u)
        return -1;
    if ((g->index_size & (g->index_size - 1u)) != 0u)
        return -1;

    mask = (uint32_t)(g->index_size - 1u);
    h = core_hash(key) & mask;
    start = h;
    for (;;) {
        uint16_t v = g->index[h];
        if (v == SLDF_CORE_INDEX_EMPTY)
            return -1;
        if ((size_t)v < g->record_count) {
            const sldf_locale_record_t* rec = &g->records[v];
            if (core_record_has_key(rec, key))
                return (int)v;
        }
        h = (h + 1u) & mask;
        if (h == start)
            return -1;
    }
}

static const sldf_locale_record_t* core_record_by_tag(const char* tag)
{
    int i;
    if (!tag)
        return NULL;
    i = core_probe_canonical(tag);
    return (i >= 0) ? &suts_sldf_core_generated.records[i] : NULL;
}

/* ── Canonicalization and structural parent ────────────────────────── */

suts_sldf_status_t sldf_locale_canonicalize(const char* tag,
                                             char* out, size_t cap)
{
    sldf_locale_id_t id;
    char tmp[SLDF_CORE_TAG_BUF];
    char normalized[SLDF_CORE_TAG_BUF];
    suts_sldf_status_t st;
    const sldf_locale_record_t* rec;
    size_t k = 0u;

    if (!tag || !out)
        return SUTS_SLDF_ERR_INVALID_ARG;
    if (cap == 0u)
        return SUTS_SLDF_ERR_OVERFLOW;
    if (!tag[0])
        return SUTS_SLDF_ERR_BAD_TAG;
    if (!core_ieq_ascii(tag, "root")) {
        /* CLDR permits `_`; canonical SLDF uses `-`. `sldf_locale_id_parse`
         * remains strict; normalization happens at this canonical boundary. */
        while (tag[k]) {
            if (k + 1u >= sizeof(normalized))
                return SUTS_SLDF_ERR_BAD_TAG;
            normalized[k] = (tag[k] == '_') ? '-' : tag[k];
            k++;
        }
    } else {
        normalized[k++] = 'r'; normalized[k++] = 'o'; normalized[k++] = 'o'; normalized[k++] = 't';
    }
    normalized[k] = '\0';

    st = core_parse_id(normalized, &id);
    if (st != SUTS_SLDF_OK)
        return st;
    st = sldf_locale_id_format(&id, tmp, sizeof(tmp));
    if (st != SUTS_SLDF_OK)
        return st;

    rec = core_record_by_tag(tmp);
    if (rec && rec->tag) {
        if (!core_copy(out, cap, rec->tag))
            return SUTS_SLDF_ERR_OVERFLOW;
        return SUTS_SLDF_OK;
    }
    if (!core_copy(out, cap, tmp))
        return SUTS_SLDF_ERR_OVERFLOW;
    return SUTS_SLDF_OK;
}

suts_sldf_status_t sldf_locale_parent_tag(const char* tag,
                                           char* out, size_t cap)
{
    sldf_locale_id_t id;
    suts_sldf_status_t st;
    char canon[SLDF_CORE_TAG_BUF];

    if (!tag || !out)
        return SUTS_SLDF_ERR_INVALID_ARG;
    /* Same canonical boundary as lookup/matching: `_` separators, case, and
     * registered aliases are normalized before structural truncation. */
    st = sldf_locale_canonicalize(tag, canon, sizeof(canon));
    if (st != SUTS_SLDF_OK)
        return st;
    st = core_parse_id(canon, &id);
    if (st != SUTS_SLDF_OK)
        return st;
    if (id.is_root)
        return SUTS_SLDF_NOT_FOUND;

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
    return sldf_locale_id_format(&id, out, cap);
}

bool sldf_locale_is_ancestor(const char* ancestor, const char* descendant)
{
    char anc[SLDF_CORE_TAG_BUF];
    char cur[SLDF_CORE_TAG_BUF];
    char next[SLDF_CORE_TAG_BUF];
    if (!ancestor || !descendant)
        return false;
    if (sldf_locale_canonicalize(ancestor, anc, sizeof(anc)) != SUTS_SLDF_OK)
        return false;
    if (sldf_locale_canonicalize(descendant, cur, sizeof(cur)) != SUTS_SLDF_OK)
        return false;
    for (;;) {
        suts_sldf_status_t st;
        if (core_streq(cur, anc))
            return true;
        st = sldf_locale_parent_tag(cur, next, sizeof(next));
        if (st != SUTS_SLDF_OK)
            return false;
        if (!core_copy(cur, sizeof(cur), next))
            return false;
    }
}

/* ── Registry enumeration and lookup ───────────────────────────────── */

size_t sldf_locale_registry_count(void)
{
    return suts_sldf_core_generated.record_count;
}

const sldf_locale_record_t* sldf_locale_record_at(size_t index)
{
    if (index >= suts_sldf_core_generated.record_count ||
        !suts_sldf_core_generated.records)
        return NULL;
    return &suts_sldf_core_generated.records[index];
}

const sldf_locale_record_t* sldf_locale_lookup(const char* tag)
{
    char canon[SLDF_CORE_TAG_BUF];
    suts_sldf_status_t st;

    st = sldf_locale_canonicalize(tag, canon, sizeof(canon));
    if (st != SUTS_SLDF_OK)
        return NULL;
    return core_record_by_tag(canon);
}

/* Deterministic closeness score. A negative score means incompatible. */
static int core_match_score(const sldf_locale_id_t* want,
                            const sldf_locale_id_t* cand)
{
    int score = 100;
    uint8_t i;
    uint8_t j;

    if (cand->is_root)
        return 1;
    if (want->is_root)
        return -1;
    if (!core_streq(want->language, cand->language))
        return -1;

    if (want->script[0]) {
        if (cand->script[0]) {
            if (!core_streq(want->script, cand->script))
                return -1;
            score += 20;
        }
    } else if (cand->script[0]) {
        score -= 2;
    }

    if (want->territory[0]) {
        if (cand->territory[0]) {
            if (core_streq(want->territory, cand->territory))
                score += 10;
            else
                score -= 5;
        }
    } else if (cand->territory[0]) {
        score -= 1;
    }

    for (i = 0u; i < want->variant_count; i++) {
        for (j = 0u; j < cand->variant_count; j++) {
            if (core_streq(want->variants[i], cand->variants[j]))
                score += 3;
        }
    }
    for (j = 0u; j < cand->variant_count; j++) {
        int found = 0;
        for (i = 0u; i < want->variant_count; i++) {
            if (core_streq(want->variants[i], cand->variants[j]))
                found = 1;
        }
        if (!found)
            score -= 3;
    }
    return score;
}

const sldf_locale_record_t* sldf_locale_best_match(const char* tag)
{
    const sldf_core_generated_t* g = &suts_sldf_core_generated;
    sldf_locale_id_t want;
    char canon[SLDF_CORE_TAG_BUF];
    size_t i;
    int best = -1;
    int best_score = -1;

    if (!tag || !tag[0])
        return NULL;
    if (sldf_locale_canonicalize(tag, canon, sizeof(canon)) != SUTS_SLDF_OK)
        return NULL;
    if (core_parse_id(canon, &want) != SUTS_SLDF_OK)
        return NULL;
    if (!g->records || g->record_count == 0u)
        return NULL;

    {
        int exact = core_probe_canonical(canon);
        if (exact >= 0)
            return &g->records[exact];
    }

    for (i = 0u; i < g->record_count; i++) {
        int score = core_match_score(&want, &g->records[i].id);
        if (score > best_score) {
            best_score = score;
            best = (int)i;
        }
    }
    return (best >= 0) ? &g->records[best] : NULL;
}

int sldf_locale_match(const char* desired,
                      const char* const* available, size_t count)
{
    sldf_locale_id_t want;
    char want_canon[SLDF_CORE_TAG_BUF];
    size_t i;
    int best = -1;
    int best_score = 0;

    if (sldf_locale_canonicalize(desired, want_canon, sizeof(want_canon)) !=
        SUTS_SLDF_OK)
        return -1;
    if (core_parse_id(want_canon, &want) != SUTS_SLDF_OK)
        return -1;
    if (!available && count > 0u)
        return -1;

    for (i = 0u; i < count; i++) {
        sldf_locale_id_t cand;
        char cand_canon[SLDF_CORE_TAG_BUF];
        int score;

        if (sldf_locale_canonicalize(available[i], cand_canon,
                                     sizeof(cand_canon)) != SUTS_SLDF_OK)
            continue;
        if (core_parse_id(cand_canon, &cand) != SUTS_SLDF_OK)
            continue;
        if (core_streq(want_canon, cand_canon))
            return (int)i;
        score = core_match_score(&want, &cand);
        if (score > best_score) {
            best_score = score;
            best = (int)i;
        }
    }
    return best;
}

const sldf_locale_record_t* sldf_locale_parent_record(
    const sldf_locale_record_t* record)
{
    const sldf_core_generated_t* g = &suts_sldf_core_generated;
    if (!record || !g->records)
        return NULL;
    if (record->parent < 0 || (size_t)record->parent >= g->record_count)
        return NULL;
    return &g->records[record->parent];
}

/* ── Formatting bridge ─────────────────────────────────────────────── */

const sldf_locale_t* sldf_locale_formatting(const sldf_locale_record_t* record)
{
    if (!record || !record->has_formatting || !record->formatting_tag)
        return NULL;
    return sldf_resolve_locale(record->formatting_tag);
}

const sldf_locale_t* sldf_locale_resolve_formatting(const char* tag)
{
    const sldf_locale_record_t* rec = sldf_locale_best_match(tag);
    while (rec) {
        if (rec->has_formatting && rec->formatting_tag) {
            const sldf_locale_t* f = sldf_resolve_locale(rec->formatting_tag);
            if (f)
                return f;
        }
        rec = sldf_locale_parent_record(rec);
    }
    return NULL;
}

/* ── Metadata versioning ───────────────────────────────────────────── */

const char* sldf_locale_core_version_string(void)
{
    return "1.0.0";
}

const char* sldf_locale_data_version(void)
{
    return suts_sldf_core_generated.data_version
               ? suts_sldf_core_generated.data_version
               : "";
}

const char* sldf_locale_schema_version(void)
{
    return suts_sldf_core_generated.schema_version
               ? suts_sldf_core_generated.schema_version
               : "";
}

const char* sldf_locale_status_name(uint8_t status)
{
    switch (status) {
    case SUTS_SLDF_LOCALE_STATUS_REGULAR:
        return "regular";
    case SUTS_SLDF_LOCALE_STATUS_DEPRECATED:
        return "deprecated";
    case SUTS_SLDF_LOCALE_STATUS_GRANDFATHERED:
        return "grandfathered";
    case SUTS_SLDF_LOCALE_STATUS_PRIVATE_USE:
        return "private-use";
    default:
        return "unknown";
    }
}

const char* sldf_locale_source_name(uint8_t source)
{
    switch (source) {
    case SUTS_SLDF_LOCALE_SOURCE_REFERENCE:
        return "reference";
    case SUTS_SLDF_LOCALE_SOURCE_CONLANG:
        return "conlang";
    case SUTS_SLDF_LOCALE_SOURCE_PLUGIN:
        return "plugin";
    default:
        return "unknown";
    }
}

/* ── Consistency checking ──────────────────────────────────────────── */

static suts_sldf_status_t core_fail(sldf_locale_validation_t* out,
                                    sldf_locale_validation_code_t code,
                                    size_t record, const char* message)
{
    if (out) {
        out->code = code;
        out->record = record;
        out->message = message;
    }
    return SUTS_SLDF_ERR_INVALID_DATA;
}

static int core_index_of_tag_linear(const char* tag)
{
    const sldf_core_generated_t* g = &suts_sldf_core_generated;
    size_t i;
    for (i = 0u; i < g->record_count; i++) {
        if (core_streq(g->records[i].tag, tag))
            return (int)i;
    }
    return -1;
}

suts_sldf_status_t sldf_locale_registry_validate(sldf_locale_validation_t* out)
{
    const sldf_core_generated_t* g = &suts_sldf_core_generated;
    size_t i;
    size_t root_count = 0u;

    if (out) {
        out->code = SUTS_SLDF_LOCALE_VALID_OK;
        out->record = (size_t)-1;
        out->message = "ok";
    }

    if (!g->records || g->record_count == 0u)
        return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_RECORD, (size_t)-1,
                         "the generated record table is empty");
    if (!g->index || g->index_size == 0u)
        return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_INDEX, (size_t)-1,
                         "the generated lookup index is empty");
    if ((g->index_size & (g->index_size - 1u)) != 0u)
        return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_INDEX, (size_t)-1,
                         "the generated lookup index is not a power of two");

    for (i = 0u; i < g->index_size; i++) {
        uint16_t v = g->index[i];
        if (v != SLDF_CORE_INDEX_EMPTY && (size_t)v >= g->record_count)
            return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_INDEX, (size_t)-1,
                             "the generated index contains an out-of-range record");
    }

    for (i = 0u; i < g->record_count; i++) {
        const sldf_locale_record_t* rec = &g->records[i];
        sldf_locale_id_t id;
        char canon[SLDF_CORE_TAG_BUF];
        uint8_t a;

        if (!rec->tag || !rec->tag[0])
            return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_RECORD, i,
                             "a record has no tag");
        if (core_parse_id(rec->tag, &id) != SUTS_SLDF_OK)
            return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_TAG, i,
                             "a record tag is not a valid SLDF identifier");
        if (sldf_locale_id_format(&id, canon, sizeof(canon)) != SUTS_SLDF_OK ||
            !core_streq(canon, rec->tag))
            return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_TAG, i,
                             "a record tag is not canonical");
        if (sldf_locale_id_format(&rec->id, canon, sizeof(canon)) != SUTS_SLDF_OK ||
            !core_streq(canon, rec->tag))
            return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_RECORD, i,
                             "a record identity does not match its tag");
        if (rec->status > SUTS_SLDF_LOCALE_STATUS_PRIVATE_USE)
            return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_RECORD, i,
                             "a record has an invalid status");
        if (rec->source > SUTS_SLDF_LOCALE_SOURCE_PLUGIN)
            return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_RECORD, i,
                             "a record has an invalid source");

        if (i > 0u) {
            int order = core_strcmp(g->records[i - 1u].tag, rec->tag);
            if (order == 0)
                return core_fail(out, SUTS_SLDF_LOCALE_VALID_DUPLICATE_TAG, i,
                                 "the record table contains a duplicate tag");
            if (order > 0)
                return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_RECORD, i,
                                 "the record table is not sorted by tag");
        }

        if (rec->id.is_root) {
            root_count++;
            if (rec->parent != -1 || (rec->parent_tag && rec->parent_tag[0]))
                return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_PARENT, i,
                                 "the root record has a parent");
            if (rec->alias_count != 0u)
                return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_ALIAS, i,
                                 "the root record has aliases");
        } else {
            if (rec->parent < 0 || (size_t)rec->parent >= g->record_count)
                return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_PARENT, i,
                                 "a record parent index is out of range");
            if ((size_t)rec->parent == i)
                return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_PARENT, i,
                                 "a record is its own parent");
            if (!rec->parent_tag ||
                !core_streq(rec->parent_tag, g->records[rec->parent].tag))
                return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_PARENT, i,
                                 "a record parent tag does not match its parent");
        }

        if (rec->has_formatting) {
            if (!rec->formatting_tag || !rec->formatting_tag[0])
                return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_FORMATTING_REFERENCE,
                                 i, "a record marks formatting but names no block");
            if (!sldf_resolve_locale(rec->formatting_tag))
                return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_FORMATTING_REFERENCE,
                                 i, "a record formatting tag is not in the legacy registry");
        } else if (rec->formatting_tag) {
            return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_FORMATTING_REFERENCE,
                             i, "a record names a formatting block but disables it");
        }

        if (rec->alias_count > 0u && !rec->aliases)
            return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_ALIAS, i,
                             "a record has an alias count but no alias table");
        for (a = 0u; a < rec->alias_count; a++) {
            sldf_locale_id_t aid;
            char acanon[SLDF_CORE_TAG_BUF];
            if (!rec->aliases || !rec->aliases[a] || !rec->aliases[a][0])
                return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_ALIAS, i,
                                 "a record has an empty alias");
            if (core_parse_id(rec->aliases[a], &aid) != SUTS_SLDF_OK)
                return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_ALIAS, i,
                                 "a record alias is not a valid SLDF identifier");
            if (sldf_locale_id_format(&aid, acanon, sizeof(acanon)) !=
                    SUTS_SLDF_OK ||
                !core_streq(acanon, rec->aliases[a]))
                return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_ALIAS, i,
                                 "a record alias is not canonical");
            if (core_index_of_tag_linear(rec->aliases[a]) >= 0)
                return core_fail(out, SUTS_SLDF_LOCALE_VALID_ALIAS_COLLISION, i,
                                 "an alias collides with a canonical record tag");
            if (core_probe_canonical(rec->aliases[a]) != (int)i)
                return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_INDEX, i,
                                 "the generated index does not map an alias to its record");
        }

        if (core_probe_canonical(rec->tag) != (int)i)
            return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_INDEX, i,
                             "the generated index does not map a tag to its record");
    }

    if (root_count != 1u)
        return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_RECORD, (size_t)-1,
                         "the dataset must contain exactly one root record");

    for (i = 0u; i < g->record_count; i++) {
        const sldf_locale_record_t* rec = &g->records[i];
        int p = rec->parent;
        size_t steps = 0u;
        while (p >= 0) {
            if ((size_t)p >= g->record_count)
                return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_PARENT, i,
                                 "a parent link points outside the record table");
            if (steps > g->record_count)
                return core_fail(out, SUTS_SLDF_LOCALE_VALID_PARENT_CYCLE, i,
                                 "a parent chain contains a cycle");
            p = g->records[p].parent;
            steps++;
        }
        if (rec->depth != steps)
            return core_fail(out, SUTS_SLDF_LOCALE_VALID_BAD_PARENT, i,
                             "a record depth does not match its parent chain");
    }

    return SUTS_SLDF_OK;
}
