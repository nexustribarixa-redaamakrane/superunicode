/* SUTS-003 Phase 8 — generated PersonNames registry + rendering. */
#include "suts/suts_sldf_person_names.h"
#include "generated/suts_sldf_person_names_data.h"
#include "suts/suts_sldf_core.h"
#include "suas/suas_sts.h"

#define PN_TAG_BUF 64u
#define PN_TOKEN_BUF 64u

enum {
  PN_PLAIN = 0,
  PN_INITIAL = 1,
  PN_MONOGRAM = 2,
  PN_MONOGRAM_ALLCAPS = 3,
  PN_ALLCAPS = 4,
  PN_INITIAL_ALLCAPS = 5,
  PN_INITIAL_RETAIN = 6
};

static size_t pn_len(const char *s) {
  size_t n = 0u;
  if (!s)
    return 0u;
  while (s[n])
    n++;
  return n;
}
static int pn_streq(const char *a, const char *b) {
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
static int pn_cmp(const char *a, const char *b) {
  size_t i = 0u;
  while (a[i] && b[i] && a[i] == b[i])
    i++;
  return (int)(unsigned char)a[i] - (int)(unsigned char)b[i];
}
static int pn_ieq(const char *a, const char *b) {
  size_t i = 0u;
  if (!a || !b)
    return 0;
  while (a[i] && b[i]) {
    char ca = a[i], cb = b[i];
    if (ca >= 'A' && ca <= 'Z')
      ca = (char)(ca - 'A' + 'a');
    if (cb >= 'A' && cb <= 'Z')
      cb = (char)(cb - 'A' + 'a');
    if (ca != cb)
      return 0;
    i++;
  }
  return a[i] == b[i];
}
static int pn_empty(sldf_person_name_value_t v) {
  return !v.value || v.length == 0u;
}
static sldf_person_name_value_t pn_empty_value(void) {
  sldf_person_name_value_t v;
  v.value = NULL;
  v.length = 0u;
  return v;
}

static int pn_record_less(const sldf_person_name_record_t *a,
                          const sldf_person_name_record_t *b) {
  int t = pn_cmp(a->tag, b->tag);
  if (t)
    return t < 0;
  if (a->order != b->order)
    return a->order < b->order;
  if (a->length != b->length)
    return a->length < b->length;
  if (a->usage != b->usage)
    return a->usage < b->usage;
  return a->formality < b->formality;
}

static size_t pn_record_bound(const char *tag, unsigned order, unsigned length,
                              unsigned usage, unsigned formality, int *found) {
  size_t lo = 0u, hi = sldf_person_name_registry_count();
  *found = 0;
  while (lo < hi) {
    size_t mid = lo + (hi - lo) / 2u;
    const sldf_person_name_record_t *m = sldf_person_name_record_at(mid);
    int t = pn_cmp(tag, m->tag);
    if (!t) {
      if (order < m->order)
        t = -1;
      else if (order > m->order)
        t = 1;
    }
    if (!t) {
      if (length < m->length)
        t = -1;
      else if (length > m->length)
        t = 1;
    }
    if (!t) {
      if (usage < m->usage)
        t = -1;
      else if (usage > m->usage)
        t = 1;
    }
    if (!t) {
      if (formality < m->formality)
        t = -1;
      else if (formality > m->formality)
        t = 1;
    }
    if (!t) {
      *found = 1;
      return mid;
    }
    if (t < 0)
      hi = mid;
    else
      lo = mid + 1u;
  }
  return lo;
}

const sldf_person_name_record_t *
sldf_person_name_record_exact(const char *tag, sldf_person_name_order_t order,
                              sldf_person_name_length_t length,
                              sldf_person_name_usage_t usage,
                              sldf_person_name_formality_t formality) {
  int found = 0;
  size_t i;
  if (!tag || order < 0 || order > 1 || length < 0 || length > 2 || usage < 0 ||
      usage > 2 || formality < 0 || formality > 1)
    return NULL;
  i = pn_record_bound(tag, (unsigned)order, (unsigned)length, (unsigned)usage,
                      (unsigned)formality, &found);
  return found ? sldf_person_name_record_at(i) : NULL;
}

static int pn_canonical_locale(const char *in, char *out, size_t cap) {
  char normalized[PN_TAG_BUF];
  size_t n = pn_len(in), i;
  if (!in || n == 0u || n >= sizeof(normalized))
    return 0;
  for (i = 0u; i < n; i++) {
    char c = in[i];
    if (c == '_')
      c = '-';
    normalized[i] = c;
  }
  normalized[n] = '\0';
  if (pn_ieq(normalized, "root")) {
    if (cap < 5u)
      return 0;
    out[0] = 'r';
    out[1] = 'o';
    out[2] = 'o';
    out[3] = 't';
    out[4] = '\0';
    return 1;
  }
  return sldf_locale_canonicalize(normalized, out, cap) == SUTS_SLDF_OK;
}

static const sldf_locale_record_t *
pn_core_anchor_canonical(const char *canonical) {
  const sldf_locale_record_t *core = sldf_locale_lookup(canonical);
  if (core)
    return core;
  {
    sldf_locale_id_t id;
    if (sldf_locale_id_parse(canonical, &id) != SUTS_SLDF_OK)
      return NULL;
    while (!id.is_root) {
      char buf[PN_TAG_BUF];
      if (id.variant_count)
        id.variant_count--;
      else if (id.territory[0])
        id.territory[0] = '\0';
      else if (id.script[0])
        id.script[0] = '\0';
      else {
        id.language[0] = '\0';
        id.is_root = 1u;
      }
      if (sldf_locale_id_format(&id, buf, sizeof(buf)) != SUTS_SLDF_OK)
        break;
      core = sldf_locale_lookup(buf);
      if (core)
        return core;
    }
  }
  return sldf_locale_lookup("root");
}

const sldf_person_name_record_t *
sldf_person_name_record(const char *locale, sldf_person_name_order_t order,
                        sldf_person_name_length_t length,
                        sldf_person_name_usage_t usage,
                        sldf_person_name_formality_t formality) {
  const sldf_locale_record_t *core;
  char canonical[PN_TAG_BUF];
  if (!locale)
    return NULL;
  if (!pn_canonical_locale(locale, canonical, sizeof(canonical)))
    return NULL;
  core = pn_core_anchor_canonical(canonical);
  if (!core)
    return NULL;
  while (core) {
    const sldf_person_name_record_t *r = sldf_person_name_record_exact(
        core->tag, order, length, usage, formality);
    if (r)
      return r;
    core = sldf_locale_parent_record(core);
  }
  return NULL;
}

static void pn_put(sucs_ex_char_t **out, size_t cap, size_t *len,
                   sucs_ex_char_t c, int emitting) {
  if (emitting && *len < cap)
    (*out)[*len] = c;
  (*len)++;
}

static int pn_utf8_next(const char **s, uint32_t *cp_out) {
  const unsigned char *p = (const unsigned char *)*s;
  unsigned char c = p[0];
  uint32_t cp;
  int need;
  int i;
  if (!c)
    return 0;
  if (c < 0x80u) {
    *cp_out = c;
    (*s)++;
    return 1;
  }
  if (c >= 0xC2u && c <= 0xDFu) {
    cp = c & 0x1Fu;
    need = 1;
  } else if (c >= 0xE0u && c <= 0xEFu) {
    cp = c & 0x0Fu;
    need = 2;
  } else if (c >= 0xF0u && c <= 0xF4u) {
    cp = c & 0x07u;
    need = 3;
  } else
    return -1;
  for (i = 1; i <= need; i++) {
    unsigned char cc = p[i];
    if ((cc & 0xC0u) != 0x80u)
      return -1;
    cp = (cp << 6) | (cc & 0x3Fu);
  }
  if ((need == 1 && cp < 0x80u) || (need == 2 && cp < 0x800u) ||
      (need == 3 && cp < 0x10000u) || cp > 0x10FFFFu ||
      (cp >= 0xD800u && cp <= 0xDFFFu))
    return -1;
  if (need == 3) {
    if (c == 0xF0u && p[1] < 0x90u)
      return -1;
    if (c == 0xF4u && p[1] > 0x8Fu)
      return -1;
  }
  *cp_out = cp;
  *s += 1 + need;
  return 1;
}

/* First grapheme-cluster length at `start`, per SUAS-006 STS. */
static size_t pn_grapheme_len_from(sldf_person_name_value_t v, size_t start) {
  suas_sts_state_t state;
  size_t k;
  if (start >= v.length)
    return 0u;
  suas_sts_init(&state, SUAS_STS_LEVEL_GRAPHEME);
  (void)suas_sts_evaluate(&state, v.value[start]);
  for (k = start + 1u; k < v.length; k++) {
    if (suas_sts_evaluate(&state, v.value[k]) != SUAS_STS_BOUNDARY_NONE)
      return k - start;
  }
  return v.length - start;
}

static void pn_put_value(sucs_ex_char_t **out, size_t cap, size_t *len,
                         sldf_person_name_value_t v, int emitting, int mode) {
  size_t i;
  if (pn_empty(v))
    return;
  if (mode == PN_INITIAL_RETAIN) {
    size_t k = 0u;
    int at_start = 1;
    while (k < v.length) {
      sucs_ex_char_t c = v.value[k];
      if (at_start && c != (sucs_ex_char_t)' ' && c != (sucs_ex_char_t)'-') {
        size_t clen = pn_grapheme_len_from(v, k);
        size_t ci;
        for (ci = 0u; ci < clen; ci++)
          pn_put(out, cap, len, v.value[k + ci], emitting);
        pn_put(out, cap, len, (sucs_ex_char_t)'.', emitting);
        at_start = 0;
        k += clen;
        continue;
      }
      if (c == (sucs_ex_char_t)' ' || c == (sucs_ex_char_t)'-') {
        size_t j = k + 1u;
        while (j < v.length &&
               (v.value[j] == (sucs_ex_char_t)' ' ||
                v.value[j] == (sucs_ex_char_t)'-'))
          j++;
        if (j < v.length) {
          pn_put(out, cap, len, c, emitting);
          at_start = 1;
        }
        k++;
        continue;
      }
      k++;
    }
    return;
  }
  if (mode == PN_INITIAL || mode == PN_INITIAL_ALLCAPS) {
    size_t clen = pn_grapheme_len_from(v, 0u);
    size_t ci;
    for (ci = 0u; ci < clen; ci++) {
      sucs_ex_char_t c = v.value[ci];
      if (mode == PN_INITIAL_ALLCAPS && c >= (sucs_ex_char_t)'a' &&
          c <= (sucs_ex_char_t)'z')
        c = (sucs_ex_char_t)(c - (sucs_ex_char_t)'a' + (sucs_ex_char_t)'A');
      pn_put(out, cap, len, c, emitting);
    }
    pn_put(out, cap, len, (sucs_ex_char_t)'.', emitting);
    return;
  }
  if (mode == PN_MONOGRAM || mode == PN_MONOGRAM_ALLCAPS) {
    size_t clen = pn_grapheme_len_from(v, 0u);
    size_t ci;
    for (ci = 0u; ci < clen; ci++) {
      sucs_ex_char_t c = v.value[ci];
      if (mode == PN_MONOGRAM_ALLCAPS && c >= (sucs_ex_char_t)'a' &&
          c <= (sucs_ex_char_t)'z')
        c = (sucs_ex_char_t)(c - (sucs_ex_char_t)'a' + (sucs_ex_char_t)'A');
      pn_put(out, cap, len, c, emitting);
    }
    return;
  }
  if (mode == PN_ALLCAPS) {
    for (i = 0u; i < v.length; i++) {
      sucs_ex_char_t c = v.value[i];
      if (c >= (sucs_ex_char_t)'a' && c <= (sucs_ex_char_t)'z')
        c = (sucs_ex_char_t)(c - (sucs_ex_char_t)'a' + (sucs_ex_char_t)'A');
      pn_put(out, cap, len, c, emitting);
    }
    return;
  }
  for (i = 0u; i < v.length; i++)
    pn_put(out, cap, len, v.value[i], emitting);
}

static sldf_person_name_value_t pn_field(const sldf_person_name_fields_t *f,
                                         const char *base) {
  if (!f)
    return pn_empty_value();
  if (pn_streq(base, "title"))
    return f->title;
  if (pn_streq(base, "given"))
    return f->given;
  if (pn_streq(base, "given2"))
    return f->given2;
  if (pn_streq(base, "surname"))
    return f->surname;
  if (pn_streq(base, "surname2"))
    return f->surname2;
  if (pn_streq(base, "generation"))
    return f->generation;
  if (pn_streq(base, "credentials"))
    return f->credentials;
  if (pn_streq(base, "given-informal"))
    return !pn_empty(f->given_informal) ? f->given_informal : f->given;
  if (pn_streq(base, "surname-prefix"))
    return f->surname_prefix;
  if (pn_streq(base, "surname-core"))
    return !pn_empty(f->surname_core) ? f->surname_core : f->surname;
  return pn_empty_value();
}

static void pn_emit_field(sucs_ex_char_t **out, size_t cap, size_t *len,
                          const char *field, const sldf_person_name_fields_t *f,
                          int mode, int emitting) {
  pn_put_value(out, cap, len, pn_field(f, field), emitting, mode);
}

static void pn_emit_token(sucs_ex_char_t **out, size_t cap, size_t *len,
                          const char *token, const sldf_person_name_fields_t *f,
                          int emitting) {
  /* Longest / combined CLDR modifiers first. */
  if (pn_streq(token, "given-informal-monogram-allCaps")) {
    pn_emit_field(out, cap, len, "given-informal", f, PN_MONOGRAM_ALLCAPS,
                  emitting);
    return;
  }
  if (pn_streq(token, "given-informal-monogram")) {
    pn_emit_field(out, cap, len, "given-informal", f, PN_MONOGRAM, emitting);
    return;
  }
  if (pn_streq(token, "given-informal-initial")) {
    pn_emit_field(out, cap, len, "given-informal", f, PN_INITIAL, emitting);
    return;
  }
  if (pn_streq(token, "given-informal")) {
    pn_emit_field(out, cap, len, "given-informal", f, PN_PLAIN, emitting);
    return;
  }
  if (pn_streq(token, "given-monogram-allCaps")) {
    pn_emit_field(out, cap, len, "given", f, PN_MONOGRAM_ALLCAPS, emitting);
    return;
  }
  if (pn_streq(token, "given-monogram")) {
    pn_emit_field(out, cap, len, "given", f, PN_MONOGRAM, emitting);
    return;
  }
  if (pn_streq(token, "given-initial-retain")) {
    pn_emit_field(out, cap, len, "given", f, PN_INITIAL_RETAIN, emitting);
    return;
  }
  if (pn_streq(token, "given-initial")) {
    pn_emit_field(out, cap, len, "given", f, PN_INITIAL, emitting);
    return;
  }
  if (pn_streq(token, "given-allCaps")) {
    pn_emit_field(out, cap, len, "given", f, PN_ALLCAPS, emitting);
    return;
  }
  if (pn_streq(token, "given2-monogram-allCaps")) {
    pn_emit_field(out, cap, len, "given2", f, PN_MONOGRAM_ALLCAPS, emitting);
    return;
  }
  if (pn_streq(token, "given2-monogram")) {
    pn_emit_field(out, cap, len, "given2", f, PN_MONOGRAM, emitting);
    return;
  }
  if (pn_streq(token, "given2-initial-retain")) {
    pn_emit_field(out, cap, len, "given2", f, PN_INITIAL_RETAIN, emitting);
    return;
  }
  if (pn_streq(token, "given2-initial")) {
    pn_emit_field(out, cap, len, "given2", f, PN_INITIAL, emitting);
    return;
  }
  if (pn_streq(token, "surname-monogram-allCaps")) {
    pn_emit_field(out, cap, len, "surname", f, PN_MONOGRAM_ALLCAPS, emitting);
    return;
  }
  if (pn_streq(token, "surname-monogram")) {
    pn_emit_field(out, cap, len, "surname", f, PN_MONOGRAM, emitting);
    return;
  }
  if (pn_streq(token, "surname2-monogram-allCaps")) {
    pn_emit_field(out, cap, len, "surname2", f, PN_MONOGRAM_ALLCAPS, emitting);
    return;
  }
  if (pn_streq(token, "surname2-monogram")) {
    pn_emit_field(out, cap, len, "surname2", f, PN_MONOGRAM, emitting);
    return;
  }
  if (pn_streq(token, "surname2-initial-retain")) {
    pn_emit_field(out, cap, len, "surname2", f, PN_INITIAL_RETAIN, emitting);
    return;
  }
  if (pn_streq(token, "surname2-initial")) {
    pn_emit_field(out, cap, len, "surname2", f, PN_INITIAL, emitting);
    return;
  }
  if (pn_streq(token, "surname-initial-retain")) {
    pn_emit_field(out, cap, len, "surname", f, PN_INITIAL_RETAIN, emitting);
    return;
  }
  if (pn_streq(token, "surname-initial")) {
    pn_emit_field(out, cap, len, "surname", f, PN_INITIAL, emitting);
    return;
  }
  if (pn_streq(token, "surname-allCaps")) {
    pn_emit_field(out, cap, len, "surname", f, PN_ALLCAPS, emitting);
    return;
  }
  if (pn_streq(token, "surname-core-initial-allCaps")) {
    pn_emit_field(out, cap, len, "surname-core", f, PN_INITIAL_ALLCAPS,
                  emitting);
    return;
  }
  if (pn_streq(token, "surname-core-initial-retain")) {
    pn_emit_field(out, cap, len, "surname-core", f, PN_INITIAL_RETAIN,
                  emitting);
    return;
  }
  if (pn_streq(token, "surname-core-initial")) {
    pn_emit_field(out, cap, len, "surname-core", f, PN_INITIAL, emitting);
    return;
  }
  if (pn_streq(token, "surname-core-monogram-allCaps")) {
    pn_emit_field(out, cap, len, "surname-core", f, PN_MONOGRAM_ALLCAPS,
                  emitting);
    return;
  }
  if (pn_streq(token, "surname-prefix-initial")) {
    pn_emit_field(out, cap, len, "surname-prefix", f, PN_INITIAL, emitting);
    return;
  }
  if (pn_streq(token, "surname-prefix-initial-allCaps")) {
    pn_emit_field(out, cap, len, "surname-prefix", f, PN_INITIAL_ALLCAPS,
                  emitting);
    return;
  }
  if (pn_streq(token, "surname") && pn_empty(f->surname) &&
      (!pn_empty(f->surname_prefix) || !pn_empty(f->surname_core))) {
    pn_emit_field(out, cap, len, "surname-prefix", f, PN_PLAIN, emitting);
    if (!pn_empty(f->surname_prefix) && !pn_empty(f->surname_core))
      pn_put(out, cap, len, (sucs_ex_char_t)' ', emitting);
    pn_emit_field(out, cap, len, "surname-core", f, PN_PLAIN, emitting);
    return;
  }
  if (pn_streq(token, "surname-core")) {
    pn_emit_field(out, cap, len, "surname-core", f, PN_PLAIN, emitting);
    return;
  }
  if (pn_streq(token, "surname-prefix")) {
    pn_emit_field(out, cap, len, "surname-prefix", f, PN_PLAIN, emitting);
    return;
  }
  pn_emit_field(out, cap, len, token, f, PN_PLAIN, emitting);
}

static void pn_render_pattern(const char *pattern,
                              const sldf_person_name_fields_t *f,
                              sucs_ex_char_t **out, size_t cap, size_t *len,
                              int emitting) {
  const char *p = pattern;
  if (!p)
    return;
  while (*p) {
    if (*p == '{') {
      const char *e = p + 1;
      char token[PN_TOKEN_BUF];
      size_t n = 0u;
      while (e[n] && e[n] != '}')
        n++;
      if (e[n] == '}' && n < sizeof(token)) {
        size_t i;
        for (i = 0u; i < n; i++)
          token[i] = e[i];
        token[n] = '\0';
        pn_emit_token(out, cap, len, token, f, emitting);
        p = e + n + 1;
        continue;
      }
    }
    if ((unsigned char)*p < 0x80u) {
      pn_put(out, cap, len, (sucs_ex_char_t)(unsigned char)*p, emitting);
      p++;
    } else {
      uint32_t cp = 0u;
      const char *before = p;
      int rc = pn_utf8_next(&p, &cp);
      if (rc <= 0) {
        p = before + 1;
        continue;
      }
      pn_put(out, cap, len, (sucs_ex_char_t)cp, emitting);
    }
  }
}

suts_sldf_status_t sldf_person_name_format(
    const char *locale, const sldf_person_name_fields_t *fields,
    sldf_person_name_order_t order, sldf_person_name_length_t length,
    sldf_person_name_usage_t usage, sldf_person_name_formality_t formality,
    sucs_ex_char_t *out, size_t cap, size_t *out_len) {
  const sldf_person_name_record_t *rec;
  size_t required;
  char canonical[PN_TAG_BUF];
  sucs_ex_char_t *cursor = NULL;
  sucs_ex_char_t *p = out;
  size_t emitted = 0u;
  if (!locale || !fields || !out || !out_len)
    return SUTS_SLDF_ERR_INVALID_ARG;
  if (order < 0 || order > 1 || length < 0 || length > 2 || usage < 0 ||
      usage > 2 || formality < 0 || formality > 1)
    return SUTS_SLDF_ERR_INVALID_ARG;
  if (!locale[0])
    return SUTS_SLDF_ERR_BAD_TAG;
  if (!pn_canonical_locale(locale, canonical, sizeof(canonical)))
    return SUTS_SLDF_ERR_BAD_TAG;
  rec = sldf_person_name_record(locale, order, length, usage, formality);
  if (!rec)
    return SUTS_SLDF_NOT_FOUND;
  required = 0u;
  pn_render_pattern(rec->pattern, fields, &cursor, 0u, &required, 0);
  if (required > cap)
    return SUTS_SLDF_ERR_OVERFLOW;
  pn_render_pattern(rec->pattern, fields, &p, cap, &emitted, 1);
  *out_len = emitted;
  return SUTS_SLDF_OK;
}

const char *sldf_person_names_version_string(void) { return "1.0.0"; }
const char *sldf_person_names_data_version(void) {
  return suts_sldf_person_names_generated.data_version;
}
const char *sldf_person_names_schema_version(void) {
  return suts_sldf_person_names_generated.schema_version;
}
size_t sldf_person_name_registry_count(void) {
  return suts_sldf_person_names_generated.record_count;
}
const sldf_person_name_record_t *sldf_person_name_record_at(size_t i) {
  return i < sldf_person_name_registry_count()
             ? &suts_sldf_person_names_generated.records[i]
             : NULL;
}

suts_sldf_status_t sldf_person_name_registry_validate(void) {
  size_t i;
  const sldf_person_name_record_t *records =
      suts_sldf_person_names_generated.records;
  if (!suts_sldf_person_names_generated.schema_version ||
      !pn_streq(suts_sldf_person_names_generated.schema_version, "1.0"))
    return SUTS_SLDF_ERR_INVALID_DATA;
  if (!suts_sldf_person_names_generated.data_version ||
      !suts_sldf_person_names_generated.data_version[0])
    return SUTS_SLDF_ERR_INVALID_DATA;
  if (!records)
    return SUTS_SLDF_ERR_INVALID_DATA;
  for (i = 0u; i < sldf_person_name_registry_count(); i++) {
    if (!records[i].tag || !records[i].tag[0] || !records[i].pattern ||
        records[i].order > 1u || records[i].length > 2u ||
        records[i].usage > 2u || records[i].formality > 1u)
      return SUTS_SLDF_ERR_INVALID_DATA;
    if (i > 0u && !pn_record_less(&records[i - 1u], &records[i]))
      return SUTS_SLDF_ERR_INVALID_DATA;
  }
  return SUTS_SLDF_OK;
}
