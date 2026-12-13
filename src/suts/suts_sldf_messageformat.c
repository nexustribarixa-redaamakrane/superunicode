/* SUTS-003 Phase 9 — generated MessageFormat registry + rendering. */
#include "suts/suts_sldf_messageformat.h"
#include "generated/suts_sldf_messageformat_data.h"
#include "suts/suts_sldf_core.h"
#include "suts/suts_sldf_numbers.h"

#define MF_TAG_BUF 64u
#define MF_TOKEN_BUF 64u

static size_t mf_len(const char *s) {
  size_t n = 0u;
  if (!s)
    return 0u;
  while (s[n])
    n++;
  return n;
}
static int mf_streq(const char *a, const char *b) {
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
static int mf_cmp(const char *a, const char *b) {
  size_t i = 0u;
  while (a[i] && b[i] && a[i] == b[i])
    i++;
  return (int)(unsigned char)a[i] - (int)(unsigned char)b[i];
}
static int mf_ieq(const char *a, const char *b) {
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
static int mf_space(char c) {
  return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}
static int mf_name_char(char c) {
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
         (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.';
}
static int mf_name_ok(const char *s) {
  size_t i;
  if (!s || !s[0])
    return 0;
  for (i = 0u; s[i]; i++)
    if (!mf_name_char(s[i]))
      return 0;
  return 1;
}

static int mf_record_cmp(const sldf_messageformat_record_t *a,
                         const sldf_messageformat_record_t *b) {
  int t = mf_cmp(a->tag, b->tag);
  if (t)
    return t;
  return mf_cmp(a->id, b->id);
}

static size_t mf_bound(const char *tag, const char *id, int *found) {
  size_t lo = 0u, hi = sldf_messageformat_registry_count();
  *found = 0;
  while (lo < hi) {
    size_t mid = lo + (hi - lo) / 2u;
    const sldf_messageformat_record_t *m = sldf_messageformat_record_at(mid);
    int t = mf_cmp(tag, m->tag);
    if (!t)
      t = mf_cmp(id, m->id);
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

const sldf_messageformat_record_t *
sldf_messageformat_record_exact(const char *tag, const char *id) {
  int found = 0;
  size_t i;
  if (!tag || !id || !id[0])
    return NULL;
  i = mf_bound(tag, id, &found);
  return found ? sldf_messageformat_record_at(i) : NULL;
}

static int mf_canonical_locale(const char *in, char *out, size_t cap) {
  char normalized[MF_TAG_BUF];
  size_t n = mf_len(in), i;
  if (!in || n == 0u || n >= sizeof(normalized))
    return 0;
  for (i = 0u; i < n; i++) {
    char c = in[i];
    if (c == '_')
      c = '-';
    normalized[i] = c;
  }
  normalized[n] = '\0';
  if (mf_ieq(normalized, "root")) {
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
mf_core_anchor_canonical(const char *canonical) {
  const sldf_locale_record_t *core = sldf_locale_lookup(canonical);
  if (core)
    return core;
  {
    sldf_locale_id_t id;
    if (sldf_locale_id_parse(canonical, &id) != SUTS_SLDF_OK)
      return NULL;
    while (!id.is_root) {
      char buf[MF_TAG_BUF];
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

const sldf_messageformat_record_t *sldf_messageformat_record(const char *locale,
                                                             const char *id) {
  const sldf_locale_record_t *core;
  char canonical[MF_TAG_BUF];
  if (!locale || !id || !id[0])
    return NULL;
  if (!mf_canonical_locale(locale, canonical, sizeof(canonical)))
    return NULL;
  if (mf_len(id) > SUTS_SLDF_MESSAGEFORMAT_MAX_ID_LEN)
    return NULL;
  core = mf_core_anchor_canonical(canonical);
  if (!core)
    return NULL;
  while (core) {
    const sldf_messageformat_record_t *r =
        sldf_messageformat_record_exact(core->tag, id);
    if (r)
      return r;
    core = sldf_locale_parent_record(core);
  }
  return NULL;
}

static void mf_put(sucs_ex_char_t **out, size_t cap, size_t *len,
                   sucs_ex_char_t c, int emitting) {
  if (emitting && *len < cap)
    (*out)[*len] = c;
  (*len)++;
}
static int mf_utf8_next(const char **s, const char *end, uint32_t *cp_out) {
  const unsigned char *p = (const unsigned char *)*s;
  unsigned char c;
  uint32_t cp;
  int need;
  int i;
  if (*s >= end)
    return 0;
  c = p[0];
  if (!c)
    return -1;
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
  if ((size_t)(end - *s) < (size_t)(1 + need))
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

static const sldf_messageformat_arg_t *
mf_arg(const sldf_messageformat_arg_t *args, size_t arg_count, const char *name,
       size_t name_len) {
  size_t i;
  if (!args)
    return NULL;
  for (i = 0u; i < arg_count; i++) {
    if (!args[i].name)
      continue;
    if (mf_len(args[i].name) == name_len) {
      size_t j;
      int same = 1;
      for (j = 0u; j < name_len; j++)
        if (args[i].name[j] != name[j]) {
          same = 0;
          break;
        }
      if (same)
        return &args[i];
    }
  }
  return NULL;
}

typedef struct {
  char name[MF_TOKEN_BUF];
  const sldf_messageformat_arg_t *src;
  /* Owned literal value for `.local $x = {|...|}` bindings. */
  sucs_ex_char_t literal_buf[MF_TOKEN_BUF];
  sldf_messageformat_arg_t literal_arg;
  int is_literal;
} mf_decl_t;

#define MF_MAX_DECLS 16

static const sldf_messageformat_arg_t *
mf_resolve_arg(const sldf_messageformat_arg_t *args, size_t arg_count,
               const mf_decl_t *decls, size_t decl_count, const char *name,
               size_t name_len) {
  size_t i;
  if (decls) {
    for (i = 0u; i < decl_count; i++) {
      {
        size_t j;
        int same = 1;
        if (mf_len(decls[i].name) != name_len)
          continue;
        for (j = 0u; j < name_len; j++)
          if (decls[i].name[j] != name[j]) { same = 0; break; }
        if (same)
          return decls[i].src;
      }
    }
  }
  return mf_arg(args, arg_count, name, name_len);
}

static void mf_emit_arg(sucs_ex_char_t **out, size_t cap, size_t *len,
                        const sldf_messageformat_arg_t *arg, int emitting) {
  size_t i;
  if (!arg || !arg->value)
    return;
  for (i = 0u; i < arg->value_length; i++)
    mf_put(out, cap, len, arg->value[i], emitting);
}

static void mf_render_span(const char *p, const char *end,
                           const sldf_messageformat_arg_t *args,
                           size_t arg_count, const mf_decl_t *decls,
                           size_t decl_count, const char *locale,
                           sucs_ex_char_t **out, size_t cap,
                           size_t *len, int emitting) {
  while (p < end) {
    if (*p == '\\' && p + 1 < end &&
        (p[1] == '{' || p[1] == '}' || p[1] == '\\')) {
      mf_put(out, cap, len, (sucs_ex_char_t)(unsigned char)p[1], emitting);
      p += 2;
      continue;
    }
    if (*p == '{' && p + 1 < end && p[1] == '|') {
      const char *r = p + 2;
      const char *q;
      while (r < end && *r != '|') {
        if (*r == '\\' && r + 1 < end &&
            (r[1] == '|' || r[1] == '\\' || r[1] == '{' || r[1] == '}'))
          r += 2;
        else
          r++;
      }
      if (r < end && r + 1 < end && r[1] == '}') {
        q = p + 2;
        while (q < r) {
          if (*q == '\\' && q + 1 < r &&
              (q[1] == '|' || q[1] == '\\' || q[1] == '{' || q[1] == '}')) {
            mf_put(out, cap, len, (sucs_ex_char_t)(unsigned char)q[1],
                   emitting);
            q += 2;
          } else if ((unsigned char)*q < 0x80u) {
            mf_put(out, cap, len, (sucs_ex_char_t)(unsigned char)*q, emitting);
            q++;
          } else {
            uint32_t cp = 0u;
            const char *before = q;
            if (mf_utf8_next(&q, r, &cp) <= 0) {
              q = before + 1;
              continue;
            }
            mf_put(out, cap, len, (sucs_ex_char_t)cp, emitting);
          }
        }
        p = r + 2;
        continue;
      }
    }
    if (*p == '{' && p + 1 < end && p[1] == '$') {
      const char *name = p + 2;
      const char *q = name;
      const char *fn = NULL;
      size_t fn_len = 0u;
      size_t name_len;
      const sldf_messageformat_arg_t *arg;
      while (q < end && (mf_name_char(*q)))
        q++;
      name_len = (size_t)(q - name);
      {
        const char *r = q;
        while (r < end && mf_space(*r))
          r++;
        if (r < end && *r == ':') {
          r++;
          while (r < end && mf_space(*r))
            r++;
          fn = r;
          while (r < end && mf_name_char(*r))
            r++;
          fn_len = (size_t)(r - fn);
          while (r < end && mf_space(*r))
            r++;
          q = r;
        }
      }
      if (q < end && *q == '}' && q > name) {
        arg = mf_resolve_arg(args, arg_count, decls, decl_count, name,
                             name_len);
        if (!fn) {
          mf_emit_arg(out, cap, len, arg, emitting);
        } else if (arg && fn_len == 6u && fn[0] == 's' && fn[1] == 't' &&
                   fn[2] == 'r' && fn[3] == 'i' && fn[4] == 'n' &&
                   fn[5] == 'g') {
          mf_emit_arg(out, cap, len, arg, emitting);
        } else if (arg && fn_len == 6u && fn[0] == 'n' && fn[1] == 'u' &&
                   fn[2] == 'm' && fn[3] == 'b' && fn[4] == 'e' &&
                   fn[5] == 'r') {
          /* :number — format ASCII decimal argument in the message locale. */
          char numbuf[128];
          sucs_ex_char_t tmp[128];
          size_t tn = 0u, k2;
          int ok_num = arg->value != NULL && arg->value_length < sizeof(numbuf);
          if (ok_num) {
            for (k2 = 0u; k2 < arg->value_length; k2++) {
              if (arg->value[k2] >= 128u) { ok_num = 0; break; }
              numbuf[k2] = (char)arg->value[k2];
            }
          }
          if (ok_num) {
            numbuf[arg->value_length] = '\0';
            if (sldf_numbers_format_decimal(locale, NULL, numbuf, tmp,
                                            sizeof(tmp) / sizeof(tmp[0]),
                                            &tn) == SUTS_SLDF_OK) {
              for (k2 = 0u; k2 < tn; k2++)
                mf_put(out, cap, len, tmp[k2], emitting);
            }
          }
        }
        p = q + 1;
        continue;
      }
    }
    if ((unsigned char)*p < 0x80u) {
      mf_put(out, cap, len, (sucs_ex_char_t)(unsigned char)*p, emitting);
      p++;
    } else {
      uint32_t cp = 0u;
      const char *before = p;
      int rc = mf_utf8_next(&p, end, &cp);
      if (rc <= 0) {
        p = before + 1;
        continue;
      }
      mf_put(out, cap, len, (sucs_ex_char_t)cp, emitting);
    }
  }
}

static const char *mf_skip_ws(const char *p, const char *end) {
  while (p < end && mf_space(*p))
    p++;
  return p;
}
static int mf_take_word(const char **p, const char *end, char *word,
                        size_t cap) {
  size_t n = 0u;
  const char *s;
  if (*p >= end)
    return 0;
  s = *p;
  while (s < end && !mf_space(*s) && *s != '}' && *s != '{') {
    if (n + 1u < cap)
      word[n++] = (*s);
    s++;
  }
  if (s == *p)
    return 0;
  word[n] = '\0';
  *p = s;
  return 1;
}
static int mf_take_key(const char **p, const char *end, char *key, size_t cap,
                       int *is_literal) {
  size_t n = 0u;
  const char *s = *p;
  if (is_literal)
    *is_literal = 0;
  if (s < end && *s == '|') { /* MF2 literal key |...|; `|*|` is not fallback */
    s++;
    while (s < end && *s != '|') {
      char c = *s;
      if (c == '\\' && s + 1 < end &&
          (s[1] == '|' || s[1] == '\\' || s[1] == '{' || s[1] == '}')) {
        c = s[1];
        s += 2;
      } else {
        s++;
      }
      if (n + 1u >= cap)
        return 0;
      key[n++] = c;
    }
    if (s >= end || *s != '|')
      return 0;
    s++;
    key[n] = '\0';
    *p = s;
    if (is_literal)
      *is_literal = 1;
    return 1;
  }
  if (s < end && *s == '*') {
    key[0] = '*';
    key[1] = '\0';
    (*p)++;
    return 1;
  }
  while (s < end && !mf_space(*s) && *s != '{') {
    if (n + 1u < cap)
      key[n++] = *s;
    s++;
  }
  if (s == *p)
    return 0;
  key[n] = '\0';
  *p = s;
  return 1;
}
static int mf_key_matches(const sldf_messageformat_arg_t *arg,
                          const char *key, int is_literal) {
  size_t klen;
  if (!is_literal && mf_streq(key, "*"))
    return 1;
  klen = mf_len(key);
  if (!arg || !arg->value || arg->value_length != klen)
    return 0;
  {
    size_t i;
    for (i = 0u; i < klen; i++) {
      sucs_ex_char_t c = arg->value[i];
      if (c > (sucs_ex_char_t)127 || (char)c != key[i])
        return 0;
    }
  }
  return 1;
}
static int mf_starts(const char *s, const char *prefix) {
  size_t i, n = mf_len(prefix);
  for (i = 0u; i < n; i++)
    if (s[i] != prefix[i])
      return 0;
  return 1;
}

static int mf_match_render(const char *pattern, const char *end,
                           const sldf_messageformat_arg_t *args,
                           size_t arg_count, const mf_decl_t *decls,
                           size_t decl_count, const char *locale,
                           sucs_ex_char_t **out, size_t cap,
                           size_t *len, int emitting) {
  const char *p = pattern;
  const char *fallback = NULL;
  size_t fallback_len = 0u;
  const char *selected = NULL;
  size_t selected_len = 0u;
  char varnames[4][MF_TOKEN_BUF];
  const sldf_messageformat_arg_t *selargs[4];
  size_t nsel = 0u;
  p = mf_skip_ws(p + 6u, end); /* `.match` length=6 */
  while (p < end && *p == '$') {
    if (nsel >= 4u)
      return SUTS_SLDF_ERR_INVALID_ARG;
    p++;
    if (!mf_take_word(&p, end, varnames[nsel], sizeof(varnames[nsel])) ||
        !mf_name_ok(varnames[nsel]))
      return SUTS_SLDF_ERR_INVALID_ARG;
    selargs[nsel] = mf_resolve_arg(args, arg_count, decls, decl_count,
                                   varnames[nsel], mf_len(varnames[nsel]));
    nsel++;
    p = mf_skip_ws(p, end);
  }
  if (nsel == 0u)
    return SUTS_SLDF_ERR_INVALID_ARG;
  while (p < end) {
    char keys[4][MF_TOKEN_BUF];
    int lits[4];
    size_t ki;
    int matched = 1;
    p = mf_skip_ws(p, end);
    if (p >= end)
      break;
    for (ki = 0u; ki < nsel; ki++) {
      p = mf_skip_ws(p, end);
      if (!mf_take_key(&p, end, keys[ki], sizeof(keys[ki]), &lits[ki]))
        return SUTS_SLDF_ERR_INVALID_ARG;
    }
    p = mf_skip_ws(p, end);
    if (p + 1 >= end || p[0] != '{' || p[1] != '{')
      return SUTS_SLDF_ERR_INVALID_ARG;
    p += 2;
    {
      const char *body = p;
      const char *close = p;
      while (close + 1 < end && !(close[0] == '}' && close[1] == '}'))
        close++;
      if (close + 1 >= end)
        return SUTS_SLDF_ERR_INVALID_ARG;
      for (ki = 0u; ki < nsel; ki++) {
        if (!lits[ki] && mf_streq(keys[ki], "*"))
          continue;
        if (!mf_key_matches(selargs[ki], keys[ki], lits[ki])) {
          matched = 0;
          break;
        }
      }
      if (nsel == 1u) {
        if (!lits[0] && mf_streq(keys[0], "*")) {
          fallback = body;
          fallback_len = (size_t)(close - body);
        } else if (!selected && matched) {
          selected = body;
          selected_len = (size_t)(close - body);
        }
      } else if (matched && !selected) {
        selected = body;
        selected_len = (size_t)(close - body);
        p = close + 2;
        break; /* ordered first-match for multi-selector */
      }
      p = close + 2;
    }
  }
  if (selected) { /* render selected */
    mf_render_span(selected, selected + selected_len, args, arg_count, decls,
                   decl_count, locale, out, cap, len, emitting);
    return SUTS_SLDF_OK;
  }
  if (fallback) {
    mf_render_span(fallback, fallback + fallback_len, args, arg_count, decls,
                   decl_count, locale, out, cap, len, emitting);
    return SUTS_SLDF_OK;
  }
  return SUTS_SLDF_NOT_FOUND;
}

suts_sldf_status_t sldf_messageformat_format(
    const char *locale, const char *id, const sldf_messageformat_arg_t *args,
    size_t arg_count, sucs_ex_char_t *out, size_t cap, size_t *out_len) {
  const sldf_messageformat_record_t *rec;
  size_t required = 0u;
  sucs_ex_char_t *cursor = NULL;
  sucs_ex_char_t *p = out;
  size_t emitted = 0u;
  char canonical[MF_TAG_BUF];
  size_t i;
  if (!locale || !id || !out || !out_len)
    return SUTS_SLDF_ERR_INVALID_ARG;
  if (!locale[0])
    return SUTS_SLDF_ERR_BAD_TAG;
  if (!id[0] || mf_len(id) > SUTS_SLDF_MESSAGEFORMAT_MAX_ID_LEN)
    return SUTS_SLDF_ERR_BAD_TAG;
  if (!mf_canonical_locale(locale, canonical, sizeof(canonical)))
    return SUTS_SLDF_ERR_BAD_TAG;
  if (args == NULL && arg_count != 0u)
    return SUTS_SLDF_ERR_INVALID_ARG;
  for (i = 0u; i < arg_count; i++) {
    if (!args[i].name || !mf_name_ok(args[i].name) ||
        mf_len(args[i].name) > SUTS_SLDF_MESSAGEFORMAT_MAX_ARG_LEN)
      return SUTS_SLDF_ERR_INVALID_ARG;
    if (args[i].value == NULL && args[i].value_length != 0u)
      return SUTS_SLDF_ERR_INVALID_ARG;
    {
      size_t j;
      for (j = 0u; j < i; j++)
        if (mf_streq(args[i].name, args[j].name))
          return SUTS_SLDF_ERR_INVALID_ARG;
    }
  }
  rec = sldf_messageformat_record(locale, id);
  if (!rec)
    return SUTS_SLDF_NOT_FOUND;
  {
    mf_decl_t decls[MF_MAX_DECLS];
    size_t decl_count = 0u;
    const char *body = rec->pattern;
    const char *end = rec->pattern + mf_len(rec->pattern);
    body = mf_skip_ws(body, end);
    /* Optional `.input {$name}` / `.input {$name :string}` declarations and
     * `.local $name = {$src}` / `.local $name = {|literal|}` declarations. */
    while ((size_t)(end - body) > 7u &&
           ((mf_starts(body, ".input") && mf_space(body[6])) ||
            (mf_starts(body, ".local") && mf_space(body[6])))) {
      char namebuf[MF_TOKEN_BUF];
      size_t nn = 0u;
      size_t d;
      if (mf_starts(body, ".local")) {
        mf_decl_t *slot;
        body = mf_skip_ws(body + 6, end);
        if (body >= end || *body != '$')
          return SUTS_SLDF_ERR_INVALID_ARG;
        body++;
        while (body < end && mf_name_char(*body)) {
          if (nn + 1u >= sizeof(namebuf))
            return SUTS_SLDF_ERR_INVALID_ARG;
          namebuf[nn++] = *body++;
        }
        namebuf[nn] = '\0';
        if (nn == 0u || !mf_name_ok(namebuf))
          return SUTS_SLDF_ERR_INVALID_ARG;
        if (decl_count >= MF_MAX_DECLS)
          return SUTS_SLDF_ERR_INVALID_ARG;
        for (d = 0u; d < decl_count; d++)
          if (mf_streq(decls[d].name, namebuf))
            return SUTS_SLDF_ERR_INVALID_ARG;
        body = mf_skip_ws(body, end);
        if (body >= end || *body != '=')
          return SUTS_SLDF_ERR_INVALID_ARG;
        body = mf_skip_ws(body + 1, end);
        if (body >= end || *body != '{')
          return SUTS_SLDF_ERR_INVALID_ARG;
        body = mf_skip_ws(body + 1, end);
        slot = &decls[decl_count];
        {
          unsigned char *raw = (unsigned char *)slot;
          size_t zb;
          for (zb = 0u; zb < sizeof(*slot); zb++)
            raw[zb] = 0u;
        }
        {
          size_t k;
          for (k = 0u; k < nn; k++)
            slot->name[k] = namebuf[k];
          slot->name[nn] = '\0';
        }
        if (body < end && *body == '|') {
          size_t ln = 0u;
          body++;
          while (body < end && *body != '|') {
            uint32_t cp = 0u;
            if (*body == '\\' && body + 1 < end &&
                (body[1] == '|' || body[1] == '\\' || body[1] == '{' ||
                 body[1] == '}')) {
              cp = (uint32_t)(unsigned char)body[1];
              body += 2;
            } else if ((unsigned char)*body < 0x80u) {
              cp = (uint32_t)(unsigned char)*body++;
            } else if (mf_utf8_next(&body, end, &cp) <= 0) {
              return SUTS_SLDF_ERR_INVALID_ARG;
            }
            if (ln >= MF_TOKEN_BUF)
              return SUTS_SLDF_ERR_INVALID_ARG;
            slot->literal_buf[ln++] = (sucs_ex_char_t)cp;
          }
          if (body >= end || *body != '|')
            return SUTS_SLDF_ERR_INVALID_ARG;
          body = mf_skip_ws(body + 1, end);
          if (body >= end || *body != '}')
            return SUTS_SLDF_ERR_INVALID_ARG;
          body++;
          slot->is_literal = 1;
          slot->literal_arg.name = slot->name;
          slot->literal_arg.value = slot->literal_buf;
          slot->literal_arg.value_length = ln;
          slot->src = &slot->literal_arg;
        } else if (body < end && *body == '$') {
          char srcbuf[MF_TOKEN_BUF];
          size_t sn = 0u;
          body++;
          while (body < end && mf_name_char(*body)) {
            if (sn + 1u >= sizeof(srcbuf))
              return SUTS_SLDF_ERR_INVALID_ARG;
            srcbuf[sn++] = *body++;
          }
          srcbuf[sn] = '\0';
          if (sn == 0u || !mf_name_ok(srcbuf) || mf_streq(srcbuf, namebuf))
            return SUTS_SLDF_ERR_INVALID_ARG;
          body = mf_skip_ws(body, end);
          if (body < end && *body == ':') {
            char fn[MF_TOKEN_BUF];
            size_t fnn = 0u;
            body = mf_skip_ws(body + 1, end);
            while (body < end && mf_name_char(*body)) {
              if (fnn + 1u >= sizeof(fn))
                return SUTS_SLDF_ERR_INVALID_ARG;
              fn[fnn++] = *body++;
            }
            fn[fnn] = '\0';
            if (!mf_streq(fn, "string"))
              return SUTS_SLDF_ERR_INVALID_ARG;
            body = mf_skip_ws(body, end);
          }
          if (body >= end || *body != '}')
            return SUTS_SLDF_ERR_INVALID_ARG;
          body++;
          slot->src = mf_resolve_arg(args, arg_count, decls, decl_count,
                                     srcbuf, sn);
        } else {
          return SUTS_SLDF_ERR_INVALID_ARG;
        }
        decl_count++;
        body = mf_skip_ws(body, end);
        continue;
      }
      body = mf_skip_ws(body + 6, end);
      if (body >= end || *body != '{')
        return SUTS_SLDF_ERR_INVALID_ARG;
      body = mf_skip_ws(body + 1, end);
      if (body >= end || *body != '$')
        return SUTS_SLDF_ERR_INVALID_ARG;
      body++;
      while (body < end && mf_name_char(*body)) {
        if (nn + 1u >= sizeof(namebuf))
          return SUTS_SLDF_ERR_INVALID_ARG;
        namebuf[nn++] = *body++;
      }
      namebuf[nn] = '\0';
      if (nn == 0u || !mf_name_ok(namebuf))
        return SUTS_SLDF_ERR_INVALID_ARG;
      body = mf_skip_ws(body, end);
      if (body < end && *body == ':') {
        char fn[MF_TOKEN_BUF];
        size_t fnn = 0u;
        body++;
        body = mf_skip_ws(body, end);
        while (body < end && mf_name_char(*body)) {
          if (fnn + 1u >= sizeof(fn))
            return SUTS_SLDF_ERR_INVALID_ARG;
          fn[fnn++] = *body++;
        }
        fn[fnn] = '\0';
        if (!mf_streq(fn, "string"))
          return SUTS_SLDF_ERR_INVALID_ARG;
        body = mf_skip_ws(body, end);
      }
      if (body >= end || *body != '}')
        return SUTS_SLDF_ERR_INVALID_ARG;
      body++;
      if (decl_count >= MF_MAX_DECLS)
        return SUTS_SLDF_ERR_INVALID_ARG;
      for (d = 0u; d < decl_count; d++)
        if (mf_streq(decls[d].name, namebuf))
          return SUTS_SLDF_ERR_INVALID_ARG;
      {
        size_t k;
        for (k = 0u; k < nn; k++)
          decls[decl_count].name[k] = namebuf[k];
        decls[decl_count].name[nn] = '\0';
        decls[decl_count].is_literal = 0;
        decls[decl_count].src = mf_arg(args, arg_count, namebuf, nn);
        decl_count++;
      }
      body = mf_skip_ws(body, end);
    }
    if (mf_starts(body, ".match")) {
      suts_sldf_status_t st;
      size_t match_required = 0u;
      st = mf_match_render(body, end, args, arg_count, decls, decl_count,
                           canonical, &cursor, 0u, &match_required, 0);
      if (st != SUTS_SLDF_OK)
        return st;
      if (match_required > cap)
        return SUTS_SLDF_ERR_OVERFLOW;
      {
        sucs_ex_char_t *op = out;
        size_t oe = 0u;
        suts_sldf_status_t ost = mf_match_render(body, end, args, arg_count,
                                                 decls, decl_count, canonical,
                                                 &op, cap, &oe, 1);
        if (ost != SUTS_SLDF_OK)
          return ost;
        *out_len = oe;
      }
      return SUTS_SLDF_OK;
    }
    {
      const char *span_start = body;
      const char *span_end = end;
      if (span_end - span_start >= 4 && span_start[0] == '{' &&
          span_start[1] == '{' && span_end[-2] == '}' && span_end[-1] == '}') {
        span_start += 2;
        span_end -= 2;
      }
      required = 0u;
      mf_render_span(span_start, span_end, args, arg_count, decls, decl_count,
                     canonical, &cursor, 0u, &required, 0);
      if (required > cap)
        return SUTS_SLDF_ERR_OVERFLOW;
      mf_render_span(span_start, span_end, args, arg_count, decls, decl_count,
                     canonical, &p, cap, &emitted, 1);
    }
  }
  *out_len = emitted;
  return SUTS_SLDF_OK;
}

const char *sldf_messageformat_version_string(void) { return "1.0.0"; }
const char *sldf_messageformat_data_version(void) {
  return suts_sldf_messageformat_generated.data_version;
}
const char *sldf_messageformat_schema_version(void) {
  return suts_sldf_messageformat_generated.schema_version;
}
size_t sldf_messageformat_registry_count(void) {
  return suts_sldf_messageformat_generated.record_count;
}
const sldf_messageformat_record_t *sldf_messageformat_record_at(size_t i) {
  return i < sldf_messageformat_registry_count()
             ? &suts_sldf_messageformat_generated.records[i]
             : NULL;
}

suts_sldf_status_t sldf_messageformat_registry_validate(void) {
  size_t i;
  const sldf_messageformat_record_t *records =
      suts_sldf_messageformat_generated.records;
  if (!suts_sldf_messageformat_generated.schema_version ||
      !mf_streq(suts_sldf_messageformat_generated.schema_version, "1.0"))
    return SUTS_SLDF_ERR_INVALID_DATA;
  if (!suts_sldf_messageformat_generated.data_version ||
      !suts_sldf_messageformat_generated.data_version[0])
    return SUTS_SLDF_ERR_INVALID_DATA;
  if (!records)
    return SUTS_SLDF_ERR_INVALID_DATA;
  for (i = 0u; i < sldf_messageformat_registry_count(); i++) {
    if (!records[i].tag || !records[i].tag[0] || !records[i].id ||
        !records[i].id[0] || !records[i].pattern)
      return SUTS_SLDF_ERR_INVALID_DATA;
    if (i > 0u) {
      int c = mf_record_cmp(&records[i - 1u], &records[i]);
      if (c >= 0)
        return SUTS_SLDF_ERR_INVALID_DATA;
    }
  }
  return SUTS_SLDF_OK;
}
