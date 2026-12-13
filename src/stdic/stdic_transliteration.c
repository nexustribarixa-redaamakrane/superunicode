/* SUStdIClib — transliteration mechanism (caller rules, longest match).
 * No built-in tables in 0.1.0; see stdic_transliteration.h. */

#include "stdic/stdic_transliteration.h"

struct rule_view {
    const sucs_ex_char_t* src;
    size_t                src_len;
    const sucs_ex_char_t* dst;
    size_t                dst_len;
};

static bool view_of(const stdic_translit_rule_t* r, bool reverse,
                    struct rule_view* v)
{
    if (reverse) {
        v->src = r->to;   v->src_len = r->to_len;
        v->dst = r->from; v->dst_len = r->from_len;
    } else {
        v->src = r->from; v->src_len = r->from_len;
        v->dst = r->to;   v->dst_len = r->to_len;
    }
    return v->src_len > 0u && v->src != NULL &&
           (v->dst_len == 0u || v->dst != NULL);
}

/* Longest matching rule at in[pos]; (size_t)-1 when none. */
static size_t best_rule(const stdic_translit_rule_t* rules, size_t count,
                        bool reverse, const sucs_ex_char_t* in, size_t n,
                        size_t pos, struct rule_view* best)
{
    size_t i, best_idx = (size_t)-1, best_len = 0u;
    for (i = 0; i < count; i++) {
        struct rule_view v;
        size_t j;
        bool match = true;
        if (!view_of(&rules[i], reverse, &v)) continue; /* pre-validated */
        if (v.src_len <= best_len || pos + v.src_len > n) continue;
        for (j = 0; j < v.src_len; j++) {
            if (in[pos + j] != v.src[j]) { match = false; break; }
        }
        if (match) {
            best_idx = i;
            best_len = v.src_len;
            *best = v;
        }
    }
    return best_idx;
}

static stdic_status_t run(const stdic_translit_rule_t* rules, size_t count,
                          bool reverse, const sucs_ex_char_t* in, size_t n,
                          sucs_ex_char_t* out, size_t cap, size_t* out_len)
{
    size_t i, pos, total = 0u;
    if (count > 0u && !rules) return STDIC_ERR_INVALID_ARG;
    if (n > 0u && !in) return STDIC_ERR_INVALID_ARG;
    if (cap > 0u && !out && n > 0u) return STDIC_ERR_INVALID_ARG;
    for (i = 0; i < count; i++) {
        struct rule_view v;
        if (!view_of(&rules[i], reverse, &v)) return STDIC_ERR_INVALID_ARG;
    }
    /* Pass 1: measure. */
    for (pos = 0u; pos < n; ) {
        struct rule_view v;
        size_t idx = best_rule(rules, count, reverse, in, n, pos, &v);
        if (idx == (size_t)-1) { total++; pos++; }
        else { total += v.dst_len; pos += v.src_len; }
    }
    if (cap < total) return STDIC_ERR_BUFFER_TOO_SMALL;
    /* Pass 2: write. */
    {
        size_t o = 0u;
        for (pos = 0u; pos < n; ) {
            struct rule_view v;
            size_t idx = best_rule(rules, count, reverse, in, n, pos, &v);
            if (idx == (size_t)-1) {
                out[o++] = in[pos++];
            } else {
                size_t j;
                for (j = 0; j < v.dst_len; j++) out[o++] = v.dst[j];
                pos += v.src_len;
            }
        }
        if (out_len) *out_len = o;
    }
    return STDIC_OK;
}

stdic_status_t stdic_transliterate(const stdic_translit_rule_t* rules,
                                   size_t rule_count,
                                   const stdic_translit_options_t* options,
                                   const sucs_ex_char_t* in, size_t n,
                                   sucs_ex_char_t* out, size_t cap,
                                   size_t* out_len)
{
    bool reverse = options ? options->reverse : false;
    return run(rules, rule_count, reverse, in, n, out, cap, out_len);
}

stdic_status_t stdic_transliterate_reverse(const stdic_translit_rule_t* rules,
                                           size_t rule_count,
                                           const sucs_ex_char_t* in, size_t n,
                                           sucs_ex_char_t* out, size_t cap,
                                           size_t* out_len)
{
    return run(rules, rule_count, true, in, n, out, cap, out_len);
}
