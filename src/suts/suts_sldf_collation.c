/* SUTS-003 Phase 5 — generated collation-locale registry on SUTS-001 SUCA. */
#include "suts/suts_sldf_collation.h"
#include "generated/suts_sldf_collation_data.h"
#include "suts/suts_sldf_core.h"

static int col_streq(const char *a, const char *b) {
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
static int col_strcmp(const char *a, const char *b) {
  size_t i = 0u;
  if (!a || !b)
    return a ? 1 : (b ? -1 : 0);
  while (a[i] && b[i] && a[i] == b[i])
    i++;
  return (int)(unsigned char)a[i] - (int)(unsigned char)b[i];
}

const char *sldf_collation_version_string(void) { return "1.0.0"; }
const char *sldf_collation_data_version(void) {
  return suts_sldf_collation_generated.data_version;
}
const char *sldf_collation_schema_version(void) {
  return suts_sldf_collation_generated.schema_version;
}
size_t sldf_collation_registry_count(void) {
  return suts_sldf_collation_generated.record_count;
}
const sldf_collation_record_t *sldf_collation_record_at(size_t i) {
  return i < suts_sldf_collation_generated.record_count
             ? &suts_sldf_collation_generated.records[i]
             : NULL;
}

const sldf_collation_record_t *sldf_collation_record_exact(const char *tag,
                                                           const char *type) {
  size_t i;
  const sldf_collation_record_t *records =
      suts_sldf_collation_generated.records;
  if (!tag || !records)
    return NULL;
  if (!type || !type[0])
    type = "standard";
  for (i = 0u; i < suts_sldf_collation_generated.record_count; i++)
    if (col_streq(records[i].tag, tag) && col_streq(records[i].type, type))
      return &records[i];
  return NULL;
}

static const sldf_locale_record_t *col_core_anchor(const char *locale) {
  const sldf_locale_record_t *core;
  if (!locale)
    return NULL;
  core = sldf_locale_lookup(locale);
  if (core)
    return core;
  /* Structural truncation fallback. */
  {
    sldf_locale_id_t id;
    if (sldf_locale_id_parse(locale, &id) != SUTS_SLDF_OK)
      return NULL;
    while (!id.is_root) {
      char buf[64];
      if (id.variant_count) {
        id.variant_count--;
        id.variants[id.variant_count][0] = '\0';
      } else if (id.territory[0])
        id.territory[0] = '\0';
      else if (id.script[0])
        id.script[0] = '\0';
      else {
        id.language[0] = '\0';
        id.is_root = 1u;
      }
      if (sldf_locale_id_format(&id, buf, sizeof(buf)) != SUTS_SLDF_OK)
        return NULL;
      core = sldf_locale_lookup(buf);
      if (core)
        return core;
    }
  }
  return sldf_locale_lookup("root");
}

static const sldf_collation_record_t *
col_find_type(const char *tag, const char *type, int fallback_standard) {
  const sldf_collation_record_t *r = sldf_collation_record_exact(tag, type);
  if (r)
    return r;
  if (fallback_standard && !col_streq(type, "standard"))
    r = sldf_collation_record_exact(tag, "standard");
  return r;
}

const sldf_collation_record_t *sldf_collation_record(const char *locale,
                                                     const char *type) {
  const sldf_locale_record_t *core = col_core_anchor(locale);
  if (!type || !type[0])
    type = "standard";
  while (core) {
    const sldf_collation_record_t *r = col_find_type(core->tag, type, 1);
    if (r)
      return r;
    core = sldf_locale_parent_record(core);
  }
  return NULL;
}

static int col_uint(const char *locale, const char *type, int field,
                    uint8_t *value) {
  const sldf_locale_record_t *core = col_core_anchor(locale);
  if (!type || !type[0])
    type = "standard";
  while (core) {
    const sldf_collation_record_t *r = col_find_type(core->tag, type, 1);
    if (r) {
      int present = 0;
      uint8_t v = 0u;
      switch (field) {
      case 0:
        present = r->has_strength;
        v = r->strength;
        break;
      case 1:
        present = r->has_backwards;
        v = r->backwards;
        break;
      case 2:
        present = r->has_normalization;
        v = r->normalization;
        break;
      case 3:
        present = r->has_case_first;
        v = r->case_first;
        break;
      case 4:
        present = r->has_numeric;
        v = r->numeric;
        break;
      case 5:
        present = r->has_alternate;
        v = r->alternate;
        break;
      default:
        break;
      }
      if (present) {
        if (value)
          *value = v;
        return 1;
      }
    }
    core = sldf_locale_parent_record(core);
  }
  return 0;
}

static suts_sldf_status_t col_status(int st) {
  if (st == SUTS_SUCA_OK)
    return SUTS_SLDF_OK;
  if (st == SUTS_SUCA_ERR_INVALID_ARG)
    return SUTS_SLDF_ERR_INVALID_ARG;
  if (st == SUTS_SUCA_ERR_BUFFER_TOO_SMALL)
    return SUTS_SLDF_ERR_OVERFLOW;
  return SUTS_SLDF_ERR_INVALID_DATA;
}

static void col_options(const char *locale, const char *type,
                        suts_suca_options_t *o) {
  uint8_t v = 0u;
  suts_suca_options_default(o);
  if (col_uint(locale, type, 0, &v))
    o->strength = (suts_suca_strength_t)v;
  if (col_uint(locale, type, 1, &v))
    o->backward_secondary = v != 0u;
  if (col_uint(locale, type, 2, &v))
    o->normalization = v != 0u;
  if (col_uint(locale, type, 3, &v))
    o->case_order = v ? SUTS_SUCA_CASE_UPPER_FIRST : SUTS_SUCA_CASE_LOWER_FIRST;
  if (col_uint(locale, type, 4,
               &v)) { /* recorded only; SUCA has no numeric knob */
  }
  if (col_uint(locale, type, 5, &v))
    o->variable = (suts_suca_variable_t)v;
}

suts_sldf_status_t sldf_collation_key(const char *locale, const char *type,
                                      const sucs_ex_char_t *text,
                                      size_t text_len,
                                      suts_suca_weight_t *scratch,
                                      size_t scratch_cap,
                                      suts_suca_key_t *key) {
  suts_suca_options_t options;
  int st;
  if (!key || (!text && text_len) || (!scratch && scratch_cap) || !locale)
    return SUTS_SLDF_ERR_INVALID_ARG;
  if (!type || !type[0])
    type = "standard";
  col_options(locale, type, &options);
  key->data = scratch;
  key->capacity = scratch_cap;
  key->length = 0u;
  st = suts_suca_key(text, text_len, &options, key);
  return col_status(st);
}

suts_sldf_status_t sldf_collation_compare(const char *locale, const char *type,
                                          const sucs_ex_char_t *a, size_t an,
                                          const sucs_ex_char_t *b, size_t bn,
                                          int *result) {
  suts_suca_options_t options;
  int st;
  if (!result || (!a && an) || (!b && bn) || !locale)
    return SUTS_SLDF_ERR_INVALID_ARG;
  if (!type || !type[0])
    type = "standard";
  col_options(locale, type, &options);
  st = suts_suca_compare(a, an, b, bn, &options, result);
  return col_status(st);
}

suts_sldf_status_t sldf_collation_registry_validate(void) {
  size_t i;
  const sldf_collation_record_t *r = suts_sldf_collation_generated.records;
  if (!r || !suts_sldf_collation_generated.record_count)
    return SUTS_SLDF_ERR_INVALID_DATA;
  for (i = 0u; i < suts_sldf_collation_generated.record_count; i++) {
    if (!r[i].tag || !r[i].type || !r[i].tag[0] || !r[i].type[0])
      return SUTS_SLDF_ERR_INVALID_DATA;
    if (r[i].strength > 5u || r[i].backwards > 1u || r[i].normalization > 1u ||
        r[i].case_first > 1u || r[i].numeric > 1u || r[i].alternate > 3u)
      return SUTS_SLDF_ERR_INVALID_DATA;
    if (i > 0u) {
      int tagcmp = col_strcmp(r[i - 1u].tag, r[i].tag);
      if (tagcmp > 0 ||
          (tagcmp == 0 && col_strcmp(r[i - 1u].type, r[i].type) >= 0))
        return SUTS_SLDF_ERR_INVALID_DATA;
    }
  }
  return SUTS_SLDF_OK;
}
