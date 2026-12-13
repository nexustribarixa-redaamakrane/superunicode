/* SUTS-003 Phase 7 — generated keyboard registry + key mapping lookup. */
#include "suts/suts_sldf_keyboards.h"
#include "generated/suts_sldf_keyboards_data.h"
#include "suts/suts_sldf_core.h"

#define KBD_TAG_BUF 64u
#define KBD_STREQ(a, b) kbd_streq((a), (b))

static size_t kbd_len(const char *s) {
  size_t n = 0u;
  if (!s)
    return 0u;
  while (s[n])
    n++;
  return n;
}
static int kbd_streq(const char *a, const char *b) {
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
static int kbd_ieq(const char *a, const char *b) {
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
static int kbd_cmp(const char *a, const char *b) {
  size_t i = 0u;
  while (a[i] && b[i] && a[i] == b[i])
    i++;
  return (int)(unsigned char)a[i] - (int)(unsigned char)b[i];
}
static int kbd_record_cmp(const sldf_keyboard_record_t *a,
                          const sldf_keyboard_record_t *b) {
  int t = kbd_cmp(a->tag, b->tag);
  if (t)
    return t;
  return kbd_cmp(a->keyboard, b->keyboard);
}
static int kbd_mapping_cmp4(const char *tag, const char *keyboard,
                            const char *layer, const char *key,
                            const sldf_keyboard_mapping_t *m) {
  int t = kbd_cmp(tag, m->tag);
  if (t)
    return t;
  t = kbd_cmp(keyboard, m->keyboard);
  if (t)
    return t;
  t = kbd_cmp(layer, m->layer);
  if (t)
    return t;
  return kbd_cmp(key, m->key);
}

const char *sldf_keyboards_version_string(void) { return "1.0.0"; }
const char *sldf_keyboards_data_version(void) {
  return suts_sldf_keyboards_generated.data_version;
}
const char *sldf_keyboards_schema_version(void) {
  return suts_sldf_keyboards_generated.schema_version;
}
size_t sldf_keyboard_registry_count(void) {
  return suts_sldf_keyboards_generated.record_count;
}
size_t sldf_keyboard_mapping_count(void) {
  return suts_sldf_keyboards_generated.mapping_count;
}
const sldf_keyboard_record_t *sldf_keyboard_record_at(size_t i) {
  return i < sldf_keyboard_registry_count()
             ? &suts_sldf_keyboards_generated.records[i]
             : NULL;
}
const sldf_keyboard_mapping_t *sldf_keyboard_mapping_at(size_t i) {
  return i < sldf_keyboard_mapping_count()
             ? &suts_sldf_keyboards_generated.mappings[i]
             : NULL;
}

static size_t kbd_record_bound(const char *tag, const char *keyboard,
                               int *found) {
  size_t lo = 0u, hi = sldf_keyboard_registry_count();
  *found = 0;
  while (lo < hi) {
    size_t mid = lo + (hi - lo) / 2u;
    int c = kbd_cmp(suts_sldf_keyboards_generated.records[mid].tag, tag);
    if (c == 0)
      c = kbd_cmp(suts_sldf_keyboards_generated.records[mid].keyboard,
                  keyboard);
    if (c == 0) {
      *found = 1;
      return mid;
    }
    if (c < 0)
      lo = mid + 1u;
    else
      hi = mid;
  }
  return lo;
}
const sldf_keyboard_record_t *sldf_keyboard_record_exact(const char *tag,
                                                         const char *keyboard) {
  int found = 0;
  size_t i;
  if (!tag || !keyboard)
    return NULL;
  i = kbd_record_bound(tag, keyboard, &found);
  return found ? &suts_sldf_keyboards_generated.records[i] : NULL;
}

static const sldf_keyboard_mapping_t *kbd_mapping_find(const char *tag,
                                                       const char *keyboard,
                                                       const char *layer,
                                                       const char *key) {
  const sldf_keyboard_mapping_t *records =
      suts_sldf_keyboards_generated.mappings;
  size_t lo = 0u, hi = sldf_keyboard_mapping_count();
  if (!records)
    return NULL;
  while (lo < hi) {
    size_t mid = lo + (hi - lo) / 2u;
    int c = kbd_mapping_cmp4(tag, keyboard, layer, key, &records[mid]);
    if (c == 0)
      return &records[mid];
    if (c < 0)
      hi = mid;
    else
      lo = mid + 1u;
  }
  return NULL;
}
const sldf_keyboard_mapping_t *sldf_keyboard_mapping_exact(const char *tag,
                                                           const char *keyboard,
                                                           const char *layer,
                                                           const char *key) {
  if (!tag || !keyboard || !layer || !key || !key[0])
    return NULL;
  return kbd_mapping_find(tag, keyboard, layer, key);
}

static int kbd_canonical_locale(const char *in, char *out, size_t cap) {
  {
    char normalized[KBD_TAG_BUF];
    size_t n = kbd_len(in), i;
    if (!in || n == 0u || n >= sizeof(normalized))
      return 0;
    for (i = 0u; i < n; i++) {
      char c = in[i];
      if (c == '_')
        c = '-';
      normalized[i] = c;
    }
    normalized[n] = '\0';
    if (kbd_ieq(normalized, "root")) {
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
}

static const sldf_locale_record_t *kbd_core_anchor(const char *locale) {
  const sldf_locale_record_t *core;
  char canonical[KBD_TAG_BUF];
  if (!kbd_canonical_locale(locale, canonical, sizeof(canonical)))
    return NULL;
  core = sldf_locale_lookup(canonical);
  if (core)
    return core;
  {
    sldf_locale_id_t id;
    if (sldf_locale_id_parse(canonical, &id) != SUTS_SLDF_OK)
      return sldf_locale_lookup("root");
    while (!id.is_root) {
      char buf[KBD_TAG_BUF];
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
const sldf_keyboard_record_t *sldf_keyboard_record(const char *locale,
                                                   const char *keyboard) {
  const sldf_locale_record_t *core;
  if (!locale)
    return NULL;
  if (!keyboard)
    keyboard = "standard";
  if (!keyboard[0])
    return NULL;
  core = kbd_core_anchor(locale);
  while (core) {
    const sldf_keyboard_record_t *r =
        sldf_keyboard_record_exact(core->tag, keyboard);
    if (r)
      return r;
    core = sldf_locale_parent_record(core);
  }
  return NULL;
}

suts_sldf_status_t sldf_keyboard_press(const char *locale, const char *keyboard,
                                       const char *layer, const char *key,
                                       sucs_ex_char_t *out, size_t cap,
                                       size_t *out_len) {
  const sldf_locale_record_t *core;
  size_t key_len;
  if (!locale || !key || !out || !out_len)
    return SUTS_SLDF_ERR_INVALID_ARG;
  if (!keyboard)
    keyboard = "standard";
  if (!layer)
    layer = "base";
  if (!keyboard[0] || !layer[0])
    return SUTS_SLDF_ERR_BAD_TAG;
  key_len = kbd_len(key);
  if (key_len == 0u)
    return SUTS_SLDF_ERR_BAD_TAG;
  if (key_len > SUTS_SLDF_KEYBOARD_MAX_KEY_LEN)
    return SUTS_SLDF_ERR_BAD_TAG;
  if (kbd_len(keyboard) > SUTS_SLDF_KEYBOARD_MAX_ID_LEN ||
      kbd_len(layer) > SUTS_SLDF_KEYBOARD_MAX_LAYER_LEN)
    return SUTS_SLDF_ERR_BAD_TAG;
  {
    char canonical[KBD_TAG_BUF];
    if (!kbd_canonical_locale(locale, canonical, sizeof(canonical)))
      return SUTS_SLDF_ERR_BAD_TAG;
    (void)canonical;
  }
  core = kbd_core_anchor(locale);
  if (!core)
    return SUTS_SLDF_ERR_BAD_TAG;
  while (core) {
    const sldf_keyboard_mapping_t *m = NULL;
    /* Per-locale fallback: requested layer, then base layer, then parent. */
    m = kbd_mapping_find(core->tag, keyboard, layer, key);
    if (!m && !kbd_streq(layer, "base"))
      m = kbd_mapping_find(core->tag, keyboard, "base", key);
    if (m) {
      if (m->output_length > cap)
        return SUTS_SLDF_ERR_OVERFLOW;
      {
        size_t i;
        for (i = 0u; i < m->output_length; i++)
          out[i] = m->output[i];
      }
      *out_len = m->output_length;
      return SUTS_SLDF_OK;
    }
    core = sldf_locale_parent_record(core);
  }
  return SUTS_SLDF_NOT_FOUND;
}

size_t sldf_keyboard_transform_count(void) {
  return suts_sldf_keyboards_generated.transform_count;
}

const sldf_keyboard_transform_t *sldf_keyboard_transform_at(size_t index) {
  return index < sldf_keyboard_transform_count()
             ? &suts_sldf_keyboards_generated.transforms[index]
             : NULL;
}

#define KBD_TRANSFORM_BUF 1024u

static int kbd_apply_transform(const sucs_ex_char_t *in, size_t in_len,
                               const sldf_keyboard_transform_t *tr,
                               sucs_ex_char_t *out, size_t cap,
                               size_t *out_len) {
  size_t i = 0u, n = 0u;
  while (i < in_len) {
    size_t k;
    int match = 0;
    if (tr->from_length > 0u && i + tr->from_length <= in_len) {
      match = 1;
      for (k = 0u; k < tr->from_length; k++)
        if (in[i + k] != tr->from[k]) { match = 0; break; }
    }
    if (match) {
      for (k = 0u; k < tr->to_length; k++) {
        if (n >= cap)
          return 0;
        out[n++] = tr->to[k];
      }
      i += tr->from_length;
    } else {
      if (n >= cap)
        return 0;
      out[n++] = in[i++];
    }
  }
  *out_len = n;
  return 1;
}

suts_sldf_status_t sldf_keyboard_transform(const char *locale,
                                          const char *keyboard,
                                          const sucs_ex_char_t *text,
                                          size_t text_len,
                                          sucs_ex_char_t *out, size_t cap,
                                          size_t *out_len) {
  const sldf_locale_record_t *chain[32];
  const sldf_locale_record_t *core;
  size_t chain_count = 0u, ci;
  sucs_ex_char_t buf_a[KBD_TRANSFORM_BUF];
  sucs_ex_char_t buf_b[KBD_TRANSFORM_BUF];
  sucs_ex_char_t *cur = buf_a;
  sucs_ex_char_t *nxt = buf_b;
  size_t cur_len = 0u, i;
  if (!locale || !out || !out_len)
    return SUTS_SLDF_ERR_INVALID_ARG;
  if (text_len > 0u && !text)
    return SUTS_SLDF_ERR_INVALID_ARG;
  if (!keyboard)
    keyboard = "standard";
  if (!keyboard[0] || kbd_len(keyboard) > SUTS_SLDF_KEYBOARD_MAX_ID_LEN)
    return SUTS_SLDF_ERR_BAD_TAG;
  {
    char canonical[KBD_TAG_BUF];
    if (!kbd_canonical_locale(locale, canonical, sizeof(canonical)))
      return SUTS_SLDF_ERR_BAD_TAG;
  }
  if (!sldf_keyboard_record(locale, keyboard))
    return SUTS_SLDF_NOT_FOUND;
  if (text_len > KBD_TRANSFORM_BUF)
    return SUTS_SLDF_ERR_OVERFLOW;
  core = kbd_core_anchor(locale);
  if (!core)
    return SUTS_SLDF_ERR_BAD_TAG;
  while (core && chain_count < 32u) {
    chain[chain_count++] = core;
    core = sldf_locale_parent_record(core);
  }
  if (core)
    return SUTS_SLDF_ERR_OVERFLOW; /* chain deeper than supported buffer */
  for (i = 0u; i < text_len; i++)
    cur[i] = text[i];
  cur_len = text_len;
  /* Apply root-first so locale rules can refine earlier output. */
  for (ci = chain_count; ci > 0u; ci--) {
    const char *tag = chain[ci - 1u]->tag;
    size_t ti;
    for (ti = 0u; ti < sldf_keyboard_transform_count(); ti++) {
      const sldf_keyboard_transform_t *tr =
          sldf_keyboard_transform_at(ti);
      size_t next_len = 0u;
      if (!tr || !kbd_streq(tr->tag, tag) ||
          !kbd_streq(tr->keyboard, keyboard))
        continue;
      if (!kbd_apply_transform(cur, cur_len, tr, nxt, KBD_TRANSFORM_BUF,
                               &next_len))
        return SUTS_SLDF_ERR_OVERFLOW;
      {
        sucs_ex_char_t *tmp = cur;
        cur = nxt;
        nxt = tmp;
      }
      cur_len = next_len;
    }
  }
  if (cur_len > cap)
    return SUTS_SLDF_ERR_OVERFLOW;
  for (i = 0u; i < cur_len; i++)
    out[i] = cur[i];
  *out_len = cur_len;
  return SUTS_SLDF_OK;
}

suts_sldf_status_t sldf_keyboard_registry_validate(void) {
  size_t i, m;
  const sldf_keyboard_record_t *records = suts_sldf_keyboards_generated.records;
  const sldf_keyboard_mapping_t *maps = suts_sldf_keyboards_generated.mappings;
  if (!suts_sldf_keyboards_generated.schema_version ||
      !kbd_streq(suts_sldf_keyboards_generated.schema_version, "1.0"))
    return SUTS_SLDF_ERR_INVALID_DATA;
  if (!suts_sldf_keyboards_generated.data_version ||
      !suts_sldf_keyboards_generated.data_version[0])
    return SUTS_SLDF_ERR_INVALID_DATA;
  if (!records || !maps)
    return SUTS_SLDF_ERR_INVALID_DATA;
  for (i = 0u; i < sldf_keyboard_registry_count(); i++) {
    if (!records[i].tag || !records[i].tag[0] || !records[i].keyboard ||
        !records[i].keyboard[0])
      return SUTS_SLDF_ERR_INVALID_DATA;
    if (i && kbd_record_cmp(&records[i - 1u], &records[i]) >= 0)
      return SUTS_SLDF_ERR_INVALID_DATA;
    if (!sldf_keyboard_record_exact(records[i].tag, records[i].keyboard))
      return SUTS_SLDF_ERR_INVALID_DATA;
  }
  for (m = 0u; m < sldf_keyboard_mapping_count(); m++) {
    if (!maps[m].tag || !maps[m].keyboard || !maps[m].layer || !maps[m].key ||
        !maps[m].key[0] || !maps[m].output)
      return SUTS_SLDF_ERR_INVALID_DATA;
    if (m) {
      int t = kbd_cmp(maps[m - 1u].tag, maps[m].tag);
      if (t == 0)
        t = kbd_cmp(maps[m - 1u].keyboard, maps[m].keyboard);
      if (t == 0)
        t = kbd_cmp(maps[m - 1u].layer, maps[m].layer);
      if (t == 0)
        t = kbd_cmp(maps[m - 1u].key, maps[m].key);
      if (t >= 0)
        return SUTS_SLDF_ERR_INVALID_DATA;
    }
    if (!sldf_keyboard_record_exact(maps[m].tag, maps[m].keyboard))
      return SUTS_SLDF_ERR_INVALID_DATA;
  }
  {
    const sldf_keyboard_transform_t *trs =
        suts_sldf_keyboards_generated.transforms;
    size_t tcount = suts_sldf_keyboards_generated.transform_count;
    if (tcount > 0u && !trs)
      return SUTS_SLDF_ERR_INVALID_DATA;
    for (m = 0u; m < tcount; m++) {
      if (!trs[m].tag || !trs[m].keyboard || !trs[m].from ||
          trs[m].from_length == 0u || !trs[m].to ||
          trs[m].to_length == 0u)
        return SUTS_SLDF_ERR_INVALID_DATA;
      if (!sldf_keyboard_record_exact(trs[m].tag, trs[m].keyboard))
        return SUTS_SLDF_ERR_INVALID_DATA;
      if (m > 0u) {
        int t = kbd_cmp(trs[m - 1u].tag, trs[m].tag);
        size_t k, n;
        if (t == 0)
          t = kbd_cmp(trs[m - 1u].keyboard, trs[m].keyboard);
        if (t == 0) {
          n = trs[m - 1u].from_length < trs[m].from_length
                  ? trs[m - 1u].from_length
                  : trs[m].from_length;
          for (k = 0u; k < n; k++) {
            if (trs[m - 1u].from[k] != trs[m].from[k]) {
              t = trs[m - 1u].from[k] < trs[m].from[k] ? -1 : 1;
              break;
            }
          }
          if (t == 0 && k == n)
            t = trs[m - 1u].from_length < trs[m].from_length ? -1 : 1;
        }
        if (t >= 0)
          return SUTS_SLDF_ERR_INVALID_DATA;
      }
    }
  }
  return SUTS_SLDF_OK;
}
