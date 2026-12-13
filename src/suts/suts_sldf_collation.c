/* SUTS-003 Phase 5 — generated collation-locale registry on SUTS-001 SUCA. */
#include "suts/suts_sldf_collation.h"
#include "generated/suts_sldf_collation_data.h"
#include "suts/suts_sldf_core.h"
#include "suts/suts_sldf_numbers.h"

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
  if (col_uint(locale, type, 4, &v)) {
    /* numeric integer runs are applied by `sldf_collation_compare`; no SUCA
     * knob */
  }
  if (col_uint(locale, type, 5, &v))
    o->variable = (suts_suca_variable_t)v;
}

static int col_digit_value(sucs_ex_char_t c, const sucs_ex_char_t digits[10]) {
  int i;
  for (i = 0; i < 10; i++)
    if (digits[i] == c)
      return i;
  if (c >= (sucs_ex_char_t)'0' && c <= (sucs_ex_char_t)'9')
    return (int)(c - (sucs_ex_char_t)'0');
  return -1;
}
static int col_is_digit(sucs_ex_char_t c, const sucs_ex_char_t digits[10]) {
  return col_digit_value(c, digits) >= 0;
}
static size_t col_digit_at(const sucs_ex_char_t *s, size_t n, size_t from,
                           const sucs_ex_char_t digits[10]) {
  size_t i;
  for (i = from; i < n; i++)
    if (col_is_digit(s[i], digits))
      return i;
  return n;
}
static int col_suca_span(const sucs_ex_char_t *a, size_t an,
                         const sucs_ex_char_t *b, size_t bn,
                         const suts_suca_options_t *o, int *result) {
  int st = suts_suca_compare(a, an, b, bn, o, result);
  if (st != SUTS_SUCA_OK)
    return st;
  return SUTS_SUCA_OK;
}
static int col_digit_run_cmp(const sucs_ex_char_t *a, size_t an,
                             const sucs_ex_char_t *b, size_t bn,
                             const sucs_ex_char_t digits[10]) {
  size_t az = 0u, bz = 0u, al, bl, k = 0u;
  while (az < an && col_digit_value(a[az], digits) == 0)
    az++;
  while (bz < bn && col_digit_value(b[bz], digits) == 0)
    bz++;
  al = an - az;
  bl = bn - bz;
  if (al != bl)
    return al < bl ? -1 : 1;
  if (al == 0u && bl == 0u)
    return 0;
  while (k < al) {
    int va = col_digit_value(a[az + k], digits);
    int vb = col_digit_value(b[bz + k], digits);
    if (va != vb)
      return va < vb ? -1 : 1;
    k++;
  }
  return 0;
}
static int col_numeric_compare(const sucs_ex_char_t *a, size_t an,
                               const sucs_ex_char_t *b, size_t bn,
                               const suts_suca_options_t *o,
                               const sucs_ex_char_t digits[10], int *result) {
  size_t i = 0u, j = 0u;
  int st;
  while (i < an && j < bn) {
    if (col_is_digit(a[i], digits) && col_is_digit(b[j], digits)) {
      size_t ai = i, bj = j, afrac = 0u, bfrac = 0u, aend, bend;
      int c;
      while (ai < an && col_is_digit(a[ai], digits))
        ai++;
      while (bj < bn && col_is_digit(b[bj], digits))
        bj++;
      aend = ai;
      bend = bj;
      if (ai + 1u < an && a[ai] == (sucs_ex_char_t)'.' &&
          col_is_digit(a[ai + 1u], digits)) {
        afrac = ai + 1u;
        while (afrac < an && col_is_digit(a[afrac], digits))
          afrac++;
        aend = afrac;
      }
      if (bj + 1u < bn && b[bj] == (sucs_ex_char_t)'.' &&
          col_is_digit(b[bj + 1u], digits)) {
        bfrac = bj + 1u;
        while (bfrac < bn && col_is_digit(b[bfrac], digits))
          bfrac++;
        bend = bfrac;
      }
      c = col_digit_run_cmp(a + i, ai - i, b + j, bj - j, digits);
      if (!c) { /* compare fractions with right zero-padding */
        size_t alen = afrac ? afrac - (ai + 1u) : 0u;
        size_t blen = bfrac ? bfrac - (bj + 1u) : 0u;
        size_t maxlen = alen > blen ? alen : blen;
        size_t k2;
        for (k2 = 0u; k2 < maxlen; k2++) {
          int da = k2 < alen ? col_digit_value(a[ai + 1u + k2], digits) : 0;
          int db = k2 < blen ? col_digit_value(b[bj + 1u + k2], digits) : 0;
          if (da != db) { c = da < db ? -1 : 1; break; }
        }
      }
      if (c) {
        *result = c;
        return SUTS_SUCA_OK;
      }
      i = aend;
      j = bend;
      continue;
    } else {
      size_t ai = col_digit_at(a, an, i, digits),
             bj = col_digit_at(b, bn, j, digits),
             aspan = ai == an ? an - i : ai - i,
             bspan = bj == bn ? bn - j : bj - j;
      int c = 0;
      st = col_suca_span(a + i, aspan, b + j, bspan, o, &c);
      if (st != SUTS_SUCA_OK)
        return st;
      if (c) {
        *result = c;
        return SUTS_SUCA_OK;
      }
      i += aspan;
      j += bspan;
    }
  }
  if (i < an || j < bn) {
    int c = 0;
    st = col_suca_span(a + i, an - i, b + j, bn - j, o, &c);
    if (st != SUTS_SUCA_OK)
      return st;
    if (c) {
      *result = c;
      return SUTS_SUCA_OK;
    }
  }
  st = col_suca_span(a, an, b, bn, o, result);
  return st;
}

suts_sldf_status_t sldf_collation_options(const char *locale, const char *type,
                                          suts_suca_options_t *out_options,
                                          uint8_t *numeric_out) {
  uint8_t v = 0u;
  if (!locale || !out_options)
    return SUTS_SLDF_ERR_INVALID_ARG;
  if (!type || !type[0])
    type = "standard";
  col_options(locale, type, out_options);
  if (numeric_out)
    *numeric_out = col_uint(locale, type, 4, &v) ? v : 0u;
  return SUTS_SLDF_OK;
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
  {
    uint8_t numeric = 0u;
    if (col_uint(locale, type, 4, &numeric) && numeric) {
      /* Numeric-aware key: transform digit runs to a sortable encoding
       * (fixed-width significant-length prefix + significant digits, then
       * optional `.` + fraction digits), then run ordinary SUCA key
       * generation once over the transformed codepoints. The transform
       * buffer is bounded; oversized transforms return OVERFLOW. */
      sucs_ex_char_t digits[SUTS_SLDF_NUMBERS_DIGIT_COUNT];
      sucs_ex_char_t transformed[4096];
      size_t tlen = 0u, ti = 0u;
      int di;
      int bad = 0;
      for (di = 0; di < 10; di++)
        digits[di] = (sucs_ex_char_t)('0' + di);
      (void)sldf_numbers_digits(locale, NULL, digits);
      while (ti < text_len && !bad) {
        if (col_is_digit(text[ti], digits)) {
          size_t istart = ti, iend = ti, fstart = 0u, fend = 0u, sig;
          size_t siglen, k;
          while (iend < text_len && col_is_digit(text[iend], digits))
            iend++;
          if (iend + 1u < text_len && text[iend] == (sucs_ex_char_t)'.' &&
              col_is_digit(text[iend + 1u], digits)) {
            fstart = iend + 1u;
            fend = fstart;
            while (fend < text_len && col_is_digit(text[fend], digits))
              fend++;
          }
          sig = istart;
          while (sig < iend && col_digit_value(text[sig], digits) == 0)
            sig++;
          siglen = iend - sig;
          if (siglen > 9999u) { bad = 1; break; }
          {
            int divv;
            for (divv = 1000; divv >= 1 && !bad; divv /= 10) {
              if (tlen >= sizeof(transformed) / sizeof(transformed[0])) { bad = 1; break; }
              transformed[tlen++] = (sucs_ex_char_t)('0' + (int)((siglen / (size_t)divv) % 10u));
            }
          }
          if (!bad) {
            if (siglen == 0u) {
              if (tlen >= sizeof(transformed) / sizeof(transformed[0])) bad = 1;
              else transformed[tlen++] = text[iend - 1u];
            } else {
              for (k = sig; k < iend && !bad; k++) {
                if (tlen >= sizeof(transformed) / sizeof(transformed[0])) bad = 1;
                else transformed[tlen++] = text[k];
              }
            }
          }
          if (!bad && fstart) {
            if (tlen >= sizeof(transformed) / sizeof(transformed[0])) bad = 1;
            else transformed[tlen++] = (sucs_ex_char_t)'.';
            for (k = fstart; k < fend && !bad; k++) {
              if (tlen >= sizeof(transformed) / sizeof(transformed[0])) bad = 1;
              else transformed[tlen++] = text[k];
            }
          }
          ti = fstart ? fend : iend;
        } else {
          if (tlen >= sizeof(transformed) / sizeof(transformed[0])) { bad = 1; break; }
          transformed[tlen++] = text[ti++];
        }
      }
      if (bad)
        return SUTS_SLDF_ERR_OVERFLOW;
      st = suts_suca_key(transformed, tlen, &options, key);
      return col_status(st);
    }
  }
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
  {
    uint8_t numeric = 0u;
    if (col_uint(locale, type, 4, &numeric) && numeric) {
      sucs_ex_char_t digits[SUTS_SLDF_NUMBERS_DIGIT_COUNT];
      int di;
      for (di = 0; di < 10; di++)
        digits[di] = (sucs_ex_char_t)('0' + di);
      /* Locale numbering-system digits (e.g. Arabic-Indic) when declared;
       * ASCII fallback is retained inside col_digit_value. */
      (void)sldf_numbers_digits(locale, NULL, digits);
      st = col_numeric_compare(a, an, b, bn, &options, digits, result);
    } else {
      st = suts_suca_compare(a, an, b, bn, &options, result);
    }
  }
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
