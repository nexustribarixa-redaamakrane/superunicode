/* SUTS-003 Phase 6 — CLDR likelySubtags + weekData generated registry.
 * Freestanding C99; immutable generated data; no XML, files, or heap. */
#include "suts/suts_sldf_supplemental.h"
#include "generated/suts_sldf_supplemental_data.h"
#include "suts/suts_sldf_core.h"

#define SUP_TAG_BUF ((size_t)SUTS_SLDF_SUPPLEMENTAL_MAX_TAG_LEN + 1u)
#define SUP_SCHEMA_VERSION "1.0"

static size_t sup_len(const char *s) {
  size_t n = 0u;
  if (!s)
    return 0u;
  while (s[n])
    n++;
  return n;
}
static int sup_streq(const char *a, const char *b) {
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
static char sup_lower(char c) {
  return (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
}
static char sup_upper(char c) {
  return (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c;
}
static int sup_cmp(const char *a, const char *b) {
  size_t i = 0u;
  while (a[i] && b[i] && a[i] == b[i])
    i++;
  return (int)(unsigned char)a[i] - (int)(unsigned char)b[i];
}

static void sup_copy(char *out, size_t cap, const char *s) {
  size_t i = 0u;
  if (cap == 0u)
    return;
  while (s[i] && i + 1u < cap) {
    out[i] = s[i];
    i++;
  }
  out[i] = '\0';
}

static const sldf_likely_subtag_t *sup_find(const char *key) {
  const sldf_likely_subtag_t *records =
      suts_sldf_supplemental_generated.likely_subtags;
  size_t lo = 0u, hi = suts_sldf_supplemental_generated.likely_subtag_count;
  if (!key || !records)
    return NULL;
  while (lo < hi) {
    size_t mid = lo + (hi - lo) / 2u;
    int c = sup_cmp(records[mid].from, key);
    if (c == 0)
      return &records[mid];
    if (c < 0)
      lo = mid + 1u;
    else
      hi = mid;
  }
  return NULL;
}

static int sup_query(char *out, size_t cap, const sldf_locale_id_t *id,
                     int want_script, int want_territory, int variant_count,
                     const sldf_likely_subtag_t **match) {
  size_t pos = 0u, i;
  int have_script = want_script && id->script[0];
  int have_territory = want_territory && id->territory[0];
  (void)cap; /* local callers always provide SUP_TAG_BUF */
  out[0] = '\0';
  if (!id->language[0])
    return 0;
  /* append language */
  {
    size_t n = sup_len(id->language);
    if (n + 1u > cap)
      return 0;
    for (i = 0u; i < n; i++)
      out[pos++] = sup_lower(id->language[i]);
    out[pos] = '\0';
  }
  if (have_script) {
    size_t n = sup_len(id->script);
    if (pos + 1u + n + 1u > cap)
      return 0;
    out[pos++] = '-';
    for (i = 0u; i < n; i++)
      out[pos++] = sup_lower(id->script[i]);
    out[pos] = '\0';
  }
  if (have_territory) {
    size_t n = sup_len(id->territory);
    if (pos + 1u + n + 1u > cap)
      return 0;
    out[pos++] = '-';
    for (i = 0u; i < n; i++)
      out[pos++] = sup_lower(id->territory[i]);
    out[pos] = '\0';
  }
  {
    int v;
    int vc = variant_count;
    if (vc < 0)
      vc = 0;
    if (vc > (int)id->variant_count)
      vc = (int)id->variant_count;
    for (v = 0; v < vc; v++) {
      const char *src = id->variants[v];
      size_t n = sup_len(src);
      if (pos + 1u + n + 1u > cap)
        return 0;
      out[pos++] = '-';
      for (i = 0u; i < n; i++)
        out[pos++] = sup_lower(src[i]);
      out[pos] = '\0';
    }
  }
  *match = sup_find(out);
  return *match != NULL;
}

static int sup_try(const sldf_locale_id_t *id, int want_script,
                   int want_territory, int variant_count,
                   const sldf_likely_subtag_t **match) {
  char key[SUP_TAG_BUF];
  return sup_query(key, sizeof(key), id, want_script, want_territory,
                   variant_count, match);
}

static int sup_normalize_key(const char *tag, char *out, size_t cap) {
  size_t i = 0u, n;
  if (!tag || !out || cap == 0u)
    return 0;
  n = sup_len(tag);
  if (n == 0u || n >= cap)
    return 0;
  for (i = 0u; i < n; i++) {
    char c = tag[i];
    if (c == '_')
      c = '-';
    out[i] = sup_lower(c);
  }
  out[n] = '\0';
  return 1;
}

static int sup_emit(char *out, size_t cap, const sldf_likely_subtag_t *rec) {
  size_t n;
  if (!rec || !rec->to)
    return -1;
  n = sup_len(rec->to);
  if (n + 1u > cap)
    return -1;
  sup_copy(out, cap, rec->to);
  return 0;
}

const char *sldf_supplemental_version_string(void) { return "1.0.0"; }
const char *sldf_supplemental_data_version(void) {
  return suts_sldf_supplemental_generated.data_version;
}
const char *sldf_supplemental_schema_version(void) {
  return suts_sldf_supplemental_generated.schema_version;
}
size_t sldf_supplemental_likely_subtag_count(void) {
  return suts_sldf_supplemental_generated.likely_subtag_count;
}
const sldf_likely_subtag_t *sldf_supplemental_likely_subtag_at(size_t index) {
  return index < suts_sldf_supplemental_generated.likely_subtag_count
             ? &suts_sldf_supplemental_generated.likely_subtags[index]
             : NULL;
}

const sldf_likely_subtag_t *
sldf_supplemental_likely_subtag_exact(const char *from) {
  char key[SUP_TAG_BUF];
  if (!sup_normalize_key(from, key, sizeof(key)))
    return NULL;
  return sup_find(key);
}

suts_sldf_status_t sldf_supplemental_likely_subtags(const char *tag, char *out,
                                                    size_t cap) {
  char normalized[SUP_TAG_BUF];
  sldf_locale_id_t id;
  const sldf_likely_subtag_t *rec = NULL;
  sldf_locale_id_t tmp;
  suts_sldf_status_t st;
  if (!tag || !out)
    return SUTS_SLDF_ERR_INVALID_ARG;
  if (cap == 0u)
    return SUTS_SLDF_ERR_OVERFLOW;
  if (!tag[0])
    return SUTS_SLDF_ERR_BAD_TAG;
  if (!sup_normalize_key(tag, normalized, sizeof(normalized)))
    return SUTS_SLDF_ERR_BAD_TAG;
  if (sup_streq(normalized, "root"))
    return SUTS_SLDF_NOT_FOUND;
  if (normalized[0] == 'r' && normalized[1] == 'o' && normalized[2] == 'o' &&
      normalized[3] == 't' && normalized[4] == '-')
    return SUTS_SLDF_ERR_BAD_TAG;
  rec = sup_find(normalized);
  if (rec) {
    if (sup_emit(out, cap, rec) != 0)
      return SUTS_SLDF_ERR_OVERFLOW;
    return SUTS_SLDF_OK;
  }

  st = sldf_locale_id_parse(normalized, &id);
  if (st != SUTS_SLDF_OK)
    return st;
  if (id.is_root)
    return SUTS_SLDF_NOT_FOUND;
  /* Reconstruct canonical key with variants; reduction proceeds in CLDR
   * order: variants first, then script/territory, language+script,
   * language+territory, language, `und`. */
  tmp = id;
  /* Variant truncation retains script + territory; each successful query
   * returns immediately in the required component-reduction order. */
  {
    int v;
    int original_variants = (int)tmp.variant_count;
    for (v = original_variants; v >= 0; v--) {
      if (sup_try(&tmp, 1, 1, v, &rec)) {
        if (sup_emit(out, cap, rec) != 0)
          return SUTS_SLDF_ERR_OVERFLOW;
        return SUTS_SLDF_OK;
      }
    }
  }
  if (tmp.script[0] && sup_try(&tmp, 1, 0, 0, &rec)) {
    if (sup_emit(out, cap, rec) != 0)
      return SUTS_SLDF_ERR_OVERFLOW;
    return SUTS_SLDF_OK;
  }
  if (tmp.territory[0] && sup_try(&tmp, 0, 1, 0, &rec)) {
    if (sup_emit(out, cap, rec) != 0)
      return SUTS_SLDF_ERR_OVERFLOW;
    return SUTS_SLDF_OK;
  }
  if (sup_try(&tmp, 0, 0, 0, &rec)) {
    if (sup_emit(out, cap, rec) != 0)
      return SUTS_SLDF_ERR_OVERFLOW;
    return SUTS_SLDF_OK;
  }
  /* Final `und` fallback. */
  rec = sup_find("und");
  if (rec) {
    if (sup_emit(out, cap, rec) != 0)
      return SUTS_SLDF_ERR_OVERFLOW;
    return SUTS_SLDF_OK;
  }
  return SUTS_SLDF_NOT_FOUND;
}

static int sup_week_normalize(const char *territory, char *out, size_t cap) {
  size_t n, i;
  if (!territory || !out || cap < 4u)
    return 0;
  n = sup_len(territory);
  if (n < 2u || n > 3u || n + 1u > cap)
    return 0;
  for (i = 0u; i < n; i++) {
    char c = territory[i];
    if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
          (c >= '0' && c <= '9')))
      return 0;
    out[i] = sup_upper(c);
  }
  out[n] = '\0';
  return 1;
}

static const sldf_week_data_t *sup_week_find(const char *territory) {
  const sldf_week_data_t *records = suts_sldf_supplemental_generated.week_data;
  size_t lo = 0u, hi = suts_sldf_supplemental_generated.week_data_count;
  if (!territory || !records)
    return NULL;
  while (lo < hi) {
    size_t mid = lo + (hi - lo) / 2u;
    int c = sup_cmp(records[mid].territory, territory);
    if (c == 0)
      return &records[mid];
    if (c < 0)
      lo = mid + 1u;
    else
      hi = mid;
  }
  return NULL;
}

size_t sldf_supplemental_week_data_count(void) {
  return suts_sldf_supplemental_generated.week_data_count;
}

const sldf_week_data_t *sldf_supplemental_week_data_at(size_t index) {
  return index < sldf_supplemental_week_data_count()
             ? &suts_sldf_supplemental_generated.week_data[index]
             : NULL;
}

const sldf_week_data_t *sldf_supplemental_week_data_exact(const char *territory) {
  char normalized[4];
  if (!sup_week_normalize(territory, normalized, sizeof(normalized)))
    return NULL;
  return sup_week_find(normalized);
}

const sldf_week_data_t *sldf_supplemental_week_data_for_locale(const char *locale) {
  char canonical[SUP_TAG_BUF];
  sldf_locale_id_t id;
  const sldf_week_data_t *rec;
  if (!locale || !locale[0])
    return NULL;
  if (sldf_locale_canonicalize(locale, canonical, sizeof(canonical)) !=
      SUTS_SLDF_OK)
    return NULL;
  if (sldf_locale_id_parse(canonical, &id) != SUTS_SLDF_OK)
    return NULL;
  if (id.is_root || !id.territory[0])
    return sup_week_find("001");
  rec = sup_week_find(id.territory);
  return rec ? rec : sup_week_find("001");
}

static const sldf_week_preference_t *sup_week_pref_find(const char *locale) {
  const sldf_week_preference_t *records =
      suts_sldf_supplemental_generated.week_preferences;
  size_t lo = 0u, hi = suts_sldf_supplemental_generated.week_preference_count;
  if (!locale || !records)
    return NULL;
  while (lo < hi) {
    size_t mid = lo + (hi - lo) / 2u;
    int c = sup_cmp(records[mid].locale, locale);
    if (c == 0)
      return &records[mid];
    if (c < 0)
      lo = mid + 1u;
    else
      hi = mid;
  }
  return NULL;
}

size_t sldf_supplemental_week_preference_count(void) {
  return suts_sldf_supplemental_generated.week_preference_count;
}

const sldf_week_preference_t *sldf_supplemental_week_preference_at(size_t index) {
  return index < sldf_supplemental_week_preference_count()
             ? &suts_sldf_supplemental_generated.week_preferences[index]
             : NULL;
}

const sldf_week_preference_t *sldf_supplemental_week_preference_exact(const char *locale) {
  char canonical[SUP_TAG_BUF];
  if (!locale || !locale[0])
    return NULL;
  if (sldf_locale_canonicalize(locale, canonical, sizeof(canonical)) != SUTS_SLDF_OK)
    return NULL;
  return sup_week_pref_find(canonical);
}

const sldf_week_preference_t *sldf_supplemental_week_preference_for_locale(const char *locale) {
  char canonical[SUP_TAG_BUF];
  sldf_locale_id_t id;
  const sldf_week_preference_t *rec;
  if (!locale || !locale[0])
    return NULL;
  if (sldf_locale_canonicalize(locale, canonical, sizeof(canonical)) != SUTS_SLDF_OK)
    return NULL;
  rec = sup_week_pref_find(canonical);
  if (rec)
    return rec;
  if (sldf_locale_id_parse(canonical, &id) != SUTS_SLDF_OK)
    return sup_week_pref_find("und");
  if (!id.is_root && id.language[0]) {
    rec = sup_week_pref_find(id.language);
    if (rec)
      return rec;
  }
  return sup_week_pref_find("und");
}

static const sldf_numbering_system_info_t *sup_numsys_find(const char *id) {
  const sldf_numbering_system_info_t *records =
      suts_sldf_supplemental_generated.numbering_systems;
  size_t lo = 0u, hi = suts_sldf_supplemental_generated.numbering_system_count;
  if (!id || !records)
    return NULL;
  while (lo < hi) {
    size_t mid = lo + (hi - lo) / 2u;
    int c = sup_cmp(records[mid].id, id);
    if (c == 0)
      return &records[mid];
    if (c < 0)
      lo = mid + 1u;
    else
      hi = mid;
  }
  return NULL;
}

size_t sldf_supplemental_numbering_system_count(void) {
  return suts_sldf_supplemental_generated.numbering_system_count;
}

const sldf_numbering_system_info_t *sldf_supplemental_numbering_system_at(size_t index) {
  return index < sldf_supplemental_numbering_system_count()
             ? &suts_sldf_supplemental_generated.numbering_systems[index]
             : NULL;
}

const sldf_numbering_system_info_t *sldf_supplemental_numbering_system_exact(const char *id) {
  char normalized[SUP_TAG_BUF];
  size_t n, i;
  if (!id || !id[0])
    return NULL;
  n = sup_len(id);
  if (n >= sizeof(normalized))
    return NULL;
  for (i = 0u; i < n; i++)
    normalized[i] = sup_lower(id[i]);
  normalized[n] = '\0';
  return sup_numsys_find(normalized);
}

static const sldf_currency_fraction_t *sup_currency_find(const char *code) {
  const sldf_currency_fraction_t *records =
      suts_sldf_supplemental_generated.currencies;
  size_t lo = 0u, hi = suts_sldf_supplemental_generated.currency_count;
  if (!code || !records)
    return NULL;
  while (lo < hi) {
    size_t mid = lo + (hi - lo) / 2u;
    int c = sup_cmp(records[mid].code, code);
    if (c == 0)
      return &records[mid];
    if (c < 0)
      lo = mid + 1u;
    else
      hi = mid;
  }
  return NULL;
}

size_t sldf_supplemental_currency_fraction_count(void) {
  return suts_sldf_supplemental_generated.currency_count;
}

const sldf_currency_fraction_t *sldf_supplemental_currency_fraction_at(size_t index) {
  return index < sldf_supplemental_currency_fraction_count()
             ? &suts_sldf_supplemental_generated.currencies[index]
             : NULL;
}

static int sup_currency_normalize(const char *code, char *out, size_t cap) {
  size_t n, i;
  if (!code || !out)
    return 0;
  n = sup_len(code);
  if (n == 0u || n + 1u > cap)
    return 0;
  for (i = 0u; i < n; i++) {
    char c = code[i];
    if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')))
      return 0;
    out[i] = sup_upper(c);
  }
  out[n] = '\0';
  return 1;
}

const sldf_currency_fraction_t *sldf_supplemental_currency_fraction_exact(const char *code) {
  char normalized[16];
  if (!sup_currency_normalize(code, normalized, sizeof(normalized)))
    return NULL;
  return sup_currency_find(normalized);
}

const sldf_currency_fraction_t *sldf_supplemental_currency_fraction_for_code(const char *code) {
  const sldf_currency_fraction_t *rec =
      sldf_supplemental_currency_fraction_exact(code);
  return rec ? rec : sup_currency_find("DEFAULT");
}

static const sldf_hour_cycle_t *sup_hours_find(const char *key) {
  const sldf_hour_cycle_t *records =
      suts_sldf_supplemental_generated.hour_cycles;
  size_t lo = 0u, hi = suts_sldf_supplemental_generated.hour_cycle_count;
  if (!key || !records)
    return NULL;
  while (lo < hi) {
    size_t mid = lo + (hi - lo) / 2u;
    int c = sup_cmp(records[mid].key, key);
    if (c == 0)
      return &records[mid];
    if (c < 0)
      lo = mid + 1u;
    else
      hi = mid;
  }
  return NULL;
}

size_t sldf_supplemental_hour_cycle_count(void) {
  return suts_sldf_supplemental_generated.hour_cycle_count;
}

const sldf_hour_cycle_t *sldf_supplemental_hour_cycle_at(size_t index) {
  return index < sldf_supplemental_hour_cycle_count()
             ? &suts_sldf_supplemental_generated.hour_cycles[index]
             : NULL;
}

const sldf_hour_cycle_t *sldf_supplemental_hour_cycle_exact(const char *key) {
  char canonical[SUP_TAG_BUF];
  char upper[8];
  size_t n, i;
  int has_sep = 0;
  if (!key || !key[0])
    return NULL;
  for (i = 0u; key[i]; i++)
    if (key[i] == '_' || key[i] == '-')
      has_sep = 1;
  if (has_sep) {
    if (sldf_locale_canonicalize(key, canonical, sizeof(canonical)) != SUTS_SLDF_OK)
      return NULL;
    return sup_hours_find(canonical);
  }
  n = sup_len(key);
  if (n < 2u || n > 3u || n + 1u > sizeof(upper))
    return NULL;
  for (i = 0u; i < n; i++) {
    char c = key[i];
    if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
          (c >= '0' && c <= '9')))
      return NULL;
    upper[i] = sup_upper(c);
  }
  upper[n] = '\0';
  return sup_hours_find(upper);
}

const sldf_hour_cycle_t *sldf_supplemental_hour_cycle_for_locale(const char *locale) {
  char canonical[SUP_TAG_BUF];
  sldf_locale_id_t id;
  const sldf_hour_cycle_t *rec;
  if (!locale || !locale[0])
    return NULL;
  if (sldf_locale_canonicalize(locale, canonical, sizeof(canonical)) != SUTS_SLDF_OK)
    return NULL;
  rec = sup_hours_find(canonical);
  if (rec)
    return rec;
  if (sldf_locale_id_parse(canonical, &id) != SUTS_SLDF_OK)
    return sup_hours_find("001");
  if (!id.is_root && id.territory[0]) {
    rec = sup_hours_find(id.territory);
    if (rec)
      return rec;
  }
  return sup_hours_find("001");
}

static const sldf_calendar_preference_t *sup_calpref_find(const char *territory) {
  const sldf_calendar_preference_t *records =
      suts_sldf_supplemental_generated.calendar_preferences;
  size_t lo = 0u, hi = suts_sldf_supplemental_generated.calendar_preference_count;
  if (!territory || !records)
    return NULL;
  while (lo < hi) {
    size_t mid = lo + (hi - lo) / 2u;
    int c = sup_cmp(records[mid].territory, territory);
    if (c == 0)
      return &records[mid];
    if (c < 0)
      lo = mid + 1u;
    else
      hi = mid;
  }
  return NULL;
}

size_t sldf_supplemental_calendar_preference_count(void) {
  return suts_sldf_supplemental_generated.calendar_preference_count;
}

const sldf_calendar_preference_t *sldf_supplemental_calendar_preference_at(size_t index) {
  return index < sldf_supplemental_calendar_preference_count()
             ? &suts_sldf_supplemental_generated.calendar_preferences[index]
             : NULL;
}

const sldf_calendar_preference_t *sldf_supplemental_calendar_preference_exact(const char *territory) {
  char normalized[8];
  size_t n, i;
  if (!territory)
    return NULL;
  n = sup_len(territory);
  if (n < 2u || n > 3u || n + 1u > sizeof(normalized))
    return NULL;
  for (i = 0u; i < n; i++) {
    char c = territory[i];
    if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
          (c >= '0' && c <= '9')))
      return NULL;
    normalized[i] = sup_upper(c);
  }
  normalized[n] = '\0';
  return sup_calpref_find(normalized);
}

const sldf_calendar_preference_t *sldf_supplemental_calendar_preference_for_locale(const char *locale) {
  char canonical[SUP_TAG_BUF];
  sldf_locale_id_t id;
  const sldf_calendar_preference_t *rec;
  if (!locale || !locale[0])
    return NULL;
  if (sldf_locale_canonicalize(locale, canonical, sizeof(canonical)) != SUTS_SLDF_OK)
    return NULL;
  if (sldf_locale_id_parse(canonical, &id) != SUTS_SLDF_OK)
    return sup_calpref_find("001");
  if (!id.is_root && id.territory[0]) {
    rec = sup_calpref_find(id.territory);
    if (rec)
      return rec;
  }
  return sup_calpref_find("001");
}

size_t sldf_supplemental_territory_contains_count(void) {
  return suts_sldf_supplemental_generated.territory_contains_count;
}

const sldf_territory_contains_t *sldf_supplemental_territory_contains_at(size_t index) {
  return index < sldf_supplemental_territory_contains_count()
             ? &suts_sldf_supplemental_generated.territory_contains[index]
             : NULL;
}

static int sup_territory_normalize(const char *code, char *out, size_t cap) {
  size_t n, i;
  if (!code || !out)
    return 0;
  n = sup_len(code);
  if (n < 2u || n > 3u || n + 1u > cap)
    return 0;
  for (i = 0u; i < n; i++) {
    char c = code[i];
    if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
          (c >= '0' && c <= '9')))
      return 0;
    out[i] = sup_upper(c);
  }
  out[n] = '\0';
  return 1;
}

bool sldf_supplemental_territory_contains(const char *ancestor,
                                          const char *descendant) {
  char anc[8], desc[8];
  const sldf_territory_contains_t *records =
      suts_sldf_supplemental_generated.territory_contains;
  size_t lo = 0u, hi = suts_sldf_supplemental_generated.territory_contains_count;
  if (!sup_territory_normalize(ancestor, anc, sizeof(anc)) ||
      !sup_territory_normalize(descendant, desc, sizeof(desc)))
    return false;
  if (sup_streq(anc, desc))
    return false;
  if (!records)
    return false;
  while (lo < hi) {
    size_t mid = lo + (hi - lo) / 2u;
    int c = sup_cmp(records[mid].ancestor, anc);
    if (c == 0)
      c = sup_cmp(records[mid].descendant, desc);
    if (c == 0)
      return true;
    if (c < 0)
      lo = mid + 1u;
    else
      hi = mid;
  }
  return false;
}

suts_sldf_status_t sldf_supplemental_registry_validate(void) {
  const sldf_likely_subtag_t *records =
      suts_sldf_supplemental_generated.likely_subtags;
  size_t i, count = suts_sldf_supplemental_generated.likely_subtag_count;
  if (!suts_sldf_supplemental_generated.schema_version ||
      !sup_streq(suts_sldf_supplemental_generated.schema_version,
                 SUP_SCHEMA_VERSION))
    return SUTS_SLDF_ERR_INVALID_DATA;
  if (!suts_sldf_supplemental_generated.data_version ||
      !suts_sldf_supplemental_generated.data_version[0])
    return SUTS_SLDF_ERR_INVALID_DATA;
  if (!records ||
      (count == 0u && suts_sldf_supplemental_generated.week_data_count == 0u &&
       suts_sldf_supplemental_generated.week_preference_count == 0u &&
       suts_sldf_supplemental_generated.numbering_system_count == 0u &&
       suts_sldf_supplemental_generated.currency_count == 0u &&
       suts_sldf_supplemental_generated.hour_cycle_count == 0u &&
       suts_sldf_supplemental_generated.calendar_preference_count == 0u &&
       suts_sldf_supplemental_generated.territory_contains_count == 0u))
    return SUTS_SLDF_ERR_INVALID_DATA;
  for (i = 0u; i < count; i++) {
    size_t j;
    if (!records[i].from || !records[i].from[0] || !records[i].to ||
        !records[i].to[0])
      return SUTS_SLDF_ERR_INVALID_DATA;
    for (j = 0u; records[i].from[j]; j++) {
      char c = records[i].from[j];
      if (c == '_' || (c >= 'A' && c <= 'Z'))
        return SUTS_SLDF_ERR_INVALID_DATA;
    }
    for (j = 0u; records[i].to[j]; j++)
      if (records[i].to[j] == '_')
        return SUTS_SLDF_ERR_INVALID_DATA;
    if (i > 0u && sup_cmp(records[i - 1u].from, records[i].from) >= 0)
      return SUTS_SLDF_ERR_INVALID_DATA;
  }
  {
    const sldf_week_data_t *weeks = suts_sldf_supplemental_generated.week_data;
    size_t wcount = suts_sldf_supplemental_generated.week_data_count;
    if (wcount > 0u) {
      if (!weeks)
        return SUTS_SLDF_ERR_INVALID_DATA;
      for (i = 0u; i < wcount; i++) {
        size_t j, tlen;
        char normalized[4];
        if (!weeks[i].territory)
          return SUTS_SLDF_ERR_INVALID_DATA;
        tlen = sup_len(weeks[i].territory);
        if (tlen < 2u || tlen > 3u)
          return SUTS_SLDF_ERR_INVALID_DATA;
        if (!sup_week_normalize(weeks[i].territory, normalized,
                                sizeof(normalized)) ||
            !sup_streq(normalized, weeks[i].territory))
          return SUTS_SLDF_ERR_INVALID_DATA;
        for (j = 0u; j < tlen; j++) {
          char c = weeks[i].territory[j];
          if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')))
            return SUTS_SLDF_ERR_INVALID_DATA;
        }
        if (weeks[i].has_first_day && weeks[i].first_day > 6u)
          return SUTS_SLDF_ERR_INVALID_DATA;
        if (weeks[i].has_weekend_start && weeks[i].weekend_start > 6u)
          return SUTS_SLDF_ERR_INVALID_DATA;
        if (weeks[i].has_weekend_end && weeks[i].weekend_end > 6u)
          return SUTS_SLDF_ERR_INVALID_DATA;
        if (weeks[i].has_min_days &&
            (weeks[i].min_days < 1u || weeks[i].min_days > 7u))
          return SUTS_SLDF_ERR_INVALID_DATA;
        if (!weeks[i].has_first_day && !weeks[i].has_min_days &&
            !weeks[i].has_weekend_start && !weeks[i].has_weekend_end)
          return SUTS_SLDF_ERR_INVALID_DATA;
        if (i > 0u &&
            sup_cmp(weeks[i - 1u].territory, weeks[i].territory) >= 0)
          return SUTS_SLDF_ERR_INVALID_DATA;
      }
      if (!sup_week_find("001"))
        return SUTS_SLDF_ERR_INVALID_DATA;
    }
  }
  {
    const sldf_week_preference_t *prefs =
        suts_sldf_supplemental_generated.week_preferences;
    size_t pcount = suts_sldf_supplemental_generated.week_preference_count;
    if (pcount > 0u) {
      if (!prefs)
        return SUTS_SLDF_ERR_INVALID_DATA;
      for (i = 0u; i < pcount; i++) {
        if (!prefs[i].locale || !prefs[i].locale[0] || !prefs[i].ordering ||
            !prefs[i].ordering[0])
          return SUTS_SLDF_ERR_INVALID_DATA;
        if (i > 0u && sup_cmp(prefs[i - 1u].locale, prefs[i].locale) >= 0)
          return SUTS_SLDF_ERR_INVALID_DATA;
      }
      if (!sup_week_pref_find("und"))
        return SUTS_SLDF_ERR_INVALID_DATA;
    }
  }
  {
    const sldf_numbering_system_info_t *systems =
        suts_sldf_supplemental_generated.numbering_systems;
    size_t scount = suts_sldf_supplemental_generated.numbering_system_count;
    if (scount > 0u) {
      if (!systems)
        return SUTS_SLDF_ERR_INVALID_DATA;
      for (i = 0u; i < scount; i++) {
        size_t j, codepoints = 0u;
        if (!systems[i].id || !systems[i].id[0])
          return SUTS_SLDF_ERR_INVALID_DATA;
        for (j = 0u; systems[i].id[j]; j++) {
          char c = systems[i].id[j];
          if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')))
            return SUTS_SLDF_ERR_INVALID_DATA;
        }
        if (systems[i].type == SUTS_SLDF_NUMBERING_SYSTEM_NUMERIC) {
          const unsigned char *p;
          if (!systems[i].digits || systems[i].rules)
            return SUTS_SLDF_ERR_INVALID_DATA;
          for (p = (const unsigned char *)systems[i].digits; *p; p++)
            if ((*p & 0xC0u) != 0x80u)
              codepoints++;
          if (codepoints != 10u)
            return SUTS_SLDF_ERR_INVALID_DATA;
        } else if (systems[i].type == SUTS_SLDF_NUMBERING_SYSTEM_ALGORITHMIC) {
          if (!systems[i].rules || !systems[i].rules[0] || systems[i].digits)
            return SUTS_SLDF_ERR_INVALID_DATA;
        } else {
          return SUTS_SLDF_ERR_INVALID_DATA;
        }
        if (i > 0u && sup_cmp(systems[i - 1u].id, systems[i].id) >= 0)
          return SUTS_SLDF_ERR_INVALID_DATA;
      }
    }
  }
  {
    const sldf_currency_fraction_t *currencies =
        suts_sldf_supplemental_generated.currencies;
    size_t ccount = suts_sldf_supplemental_generated.currency_count;
    if (ccount > 0u) {
      if (!currencies)
        return SUTS_SLDF_ERR_INVALID_DATA;
      for (i = 0u; i < ccount; i++) {
        char normalized[16];
        if (!currencies[i].code || !currencies[i].code[0])
          return SUTS_SLDF_ERR_INVALID_DATA;
        if (!sup_currency_normalize(currencies[i].code, normalized,
                                    sizeof(normalized)) ||
            !sup_streq(normalized, currencies[i].code))
          return SUTS_SLDF_ERR_INVALID_DATA;
        if (currencies[i].digits > 9u)
          return SUTS_SLDF_ERR_INVALID_DATA;
        if (currencies[i].has_cash_digits && currencies[i].cash_digits > 9u)
          return SUTS_SLDF_ERR_INVALID_DATA;
        if (i > 0u && sup_cmp(currencies[i - 1u].code, currencies[i].code) >= 0)
          return SUTS_SLDF_ERR_INVALID_DATA;
      }
      if (!sup_currency_find("DEFAULT"))
        return SUTS_SLDF_ERR_INVALID_DATA;
    }
  }
  {
    const sldf_hour_cycle_t *hours =
        suts_sldf_supplemental_generated.hour_cycles;
    size_t hcount = suts_sldf_supplemental_generated.hour_cycle_count;
    if (hcount > 0u) {
      if (!hours)
        return SUTS_SLDF_ERR_INVALID_DATA;
      for (i = 0u; i < hcount; i++) {
        const char *p;
        if (!hours[i].key || !hours[i].key[0] || !hours[i].preferred ||
            !hours[i].allowed)
          return SUTS_SLDF_ERR_INVALID_DATA;
        if (!(sup_streq(hours[i].preferred, "H") ||
              sup_streq(hours[i].preferred, "h") ||
              sup_streq(hours[i].preferred, "K") ||
              sup_streq(hours[i].preferred, "k")))
          return SUTS_SLDF_ERR_INVALID_DATA;
        for (p = hours[i].allowed; *p;) {
          const char *e = p;
          size_t n;
          while (*e && *e != ' ')
            e++;
          n = (size_t)(e - p);
          if (!((n == 1u && (p[0] == 'H' || p[0] == 'h' || p[0] == 'K' ||
                             p[0] == 'k')) ||
                (n == 2u && ((p[0] == 'h' && p[1] == 'b') ||
                             (p[0] == 'h' && p[1] == 'B')))))
            return SUTS_SLDF_ERR_INVALID_DATA;
          p = *e ? e + 1 : e;
          if (*e && !*p)
            return SUTS_SLDF_ERR_INVALID_DATA;
        }
        if (i > 0u && sup_cmp(hours[i - 1u].key, hours[i].key) >= 0)
          return SUTS_SLDF_ERR_INVALID_DATA;
      }
      if (!sup_hours_find("001"))
        return SUTS_SLDF_ERR_INVALID_DATA;
    }
  }
  {
    const sldf_calendar_preference_t *prefs =
        suts_sldf_supplemental_generated.calendar_preferences;
    size_t pcount = suts_sldf_supplemental_generated.calendar_preference_count;
    if (pcount > 0u) {
      if (!prefs)
        return SUTS_SLDF_ERR_INVALID_DATA;
      for (i = 0u; i < pcount; i++) {
        if (!prefs[i].territory || !prefs[i].territory[0] ||
            !prefs[i].ordering || !prefs[i].ordering[0])
          return SUTS_SLDF_ERR_INVALID_DATA;
        if (i > 0u && sup_cmp(prefs[i - 1u].territory, prefs[i].territory) >= 0)
          return SUTS_SLDF_ERR_INVALID_DATA;
      }
      if (!sup_calpref_find("001"))
        return SUTS_SLDF_ERR_INVALID_DATA;
    }
  }
  {
    const sldf_territory_contains_t *pairs =
        suts_sldf_supplemental_generated.territory_contains;
    size_t pcount = suts_sldf_supplemental_generated.territory_contains_count;
    if (pcount > 0u) {
      if (!pairs)
        return SUTS_SLDF_ERR_INVALID_DATA;
      for (i = 0u; i < pcount; i++) {
        char anc[8], desc[8];
        if (!sup_territory_normalize(pairs[i].ancestor, anc, sizeof(anc)) ||
            !sup_streq(anc, pairs[i].ancestor))
          return SUTS_SLDF_ERR_INVALID_DATA;
        if (!sup_territory_normalize(pairs[i].descendant, desc, sizeof(desc)) ||
            !sup_streq(desc, pairs[i].descendant))
          return SUTS_SLDF_ERR_INVALID_DATA;
        if (sup_streq(pairs[i].ancestor, pairs[i].descendant))
          return SUTS_SLDF_ERR_INVALID_DATA;
        if (i > 0u) {
          int c = sup_cmp(pairs[i - 1u].ancestor, pairs[i].ancestor);
          if (c == 0)
            c = sup_cmp(pairs[i - 1u].descendant, pairs[i].descendant);
          if (c >= 0)
            return SUTS_SLDF_ERR_INVALID_DATA;
        }
      }
    }
  }
  return SUTS_SLDF_OK;
}

/* Runtime ends with immutable generated data; no hosted facilities. */
