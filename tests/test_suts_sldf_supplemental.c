/* SUTS-003 Phase 6 Supplemental likelySubtags tests. */
#include "suts/suts_sldf_supplemental.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void ok_tag(const char *in, const char *want) {
  char out[SUTS_SLDF_SUPPLEMENTAL_MAX_TAG_LEN + 1u];
  memset(out, 0, sizeof(out));
  assert(sldf_supplemental_likely_subtags(in, out, sizeof(out)) ==
         SUTS_SLDF_OK);
  if (strcmp(out, want) != 0) {
    fprintf(stderr, "%s -> %s, wanted %s\n", in, out, want);
    assert(0);
  }
  assert(strstr(out, "↑↑↑") == NULL);
}
static void reject(const char *in, suts_sldf_status_t st) {
  char out[64];
  assert(sldf_supplemental_likely_subtags(in, out, sizeof(out)) == st);
}

int main(void) {
  size_t i;
  const sldf_likely_subtag_t *rec;
  const sldf_likely_subtag_t *prev;
  assert(strcmp(sldf_supplemental_version_string(), "1.0.0") == 0);
  assert(strcmp(sldf_supplemental_schema_version(), "1.0") == 0);
  assert(sldf_supplemental_data_version()[0] != '\0');
  assert(sldf_supplemental_likely_subtag_count() == 7868u);
  assert(sldf_supplemental_likely_subtag_at(0) != NULL);
  assert(sldf_supplemental_likely_subtag_at(
             sldf_supplemental_likely_subtag_count()) == NULL);
  assert(sldf_supplemental_likely_subtag_at(99999u) == NULL);
  assert(sldf_supplemental_registry_validate() == SUTS_SLDF_OK);

  /* generated sorted + inheritance markers never leak */
  prev = sldf_supplemental_likely_subtag_at(0);
  for (i = 1u; i < sldf_supplemental_likely_subtag_count(); i++) {
    rec = sldf_supplemental_likely_subtag_at(i);
    assert(strcmp(prev->from, rec->from) < 0);
    assert(strstr(rec->to, "↑↑↑") == NULL);
    assert(strstr(rec->from, "↑↑↑") == NULL);
    prev = rec;
  }
  rec = sldf_supplemental_likely_subtag_exact("UND_AD");
  assert(rec != NULL); /* `_` + case + exact normalization */
  assert(sldf_supplemental_likely_subtag_exact("en") != NULL);
  assert(sldf_supplemental_likely_subtag_exact("EN") != NULL);
  assert(strcmp(rec->from, "und-ad") == 0);
  assert(strcmp(rec->to, "ca-Latn-AD") == 0);
  assert(rec->to[0] != '\0');
  assert(sldf_supplemental_likely_subtag_exact("not-there") == NULL);
  assert(sldf_supplemental_likely_subtag_exact(NULL) == NULL);
  assert(sldf_supplemental_likely_subtag_exact("") == NULL);

  /* Required common locales + CLDR matching. */
  ok_tag("en", "en-Latn-US");
  ok_tag("de", "de-Latn-DE");
  ok_tag("zh", "zh-Hans-CN");
  ok_tag("sr", "sr-Cyrl-RS");
  ok_tag("und", "en-Latn-US");
  ok_tag("EN_US", "en-Latn-US");
  ok_tag("en-Latn-US", "en-Latn-US");
  ok_tag("zh-Hant", "zh-Hant-TW");
  ok_tag("zh-AU", "zh-Hant-AU");
  ok_tag("sr-ME", "sr-Latn-ME");
  ok_tag("und-AD", "ca-Latn-AD");
  ok_tag("en-Latn-US-POSIX", "en-Latn-US"); /* variants truncated */
  ok_tag("zh-Hans-CN-POSIX", "zh-Hans-CN"); /* variants truncated */
  ok_tag("und-AD", "ca-Latn-AD");
  ok_tag("und_AD", "ca-Latn-AD");
  ok_tag("en", "en-Latn-US");

  /* reduced territory/script: choose generated keys whose shorter forms exist.
   */
  ok_tag("zh-AU", "zh-Hant-AU");
  ok_tag("zh-Hant", "zh-Hant-TW");
  ok_tag("sr-ME", "sr-Latn-ME");
  ok_tag("de-DE", "de-Latn-DE");
  ok_tag("de-Latn", "de-Latn-DE"); /* `de-Latn` reduction checks language before
                                      invented script key */

  /* root + not-found */
  reject("root", SUTS_SLDF_NOT_FOUND);
  reject("ROOT", SUTS_SLDF_NOT_FOUND);
  reject("root_XX", SUTS_SLDF_ERR_BAD_TAG);
  reject("root-XX", SUTS_SLDF_ERR_BAD_TAG);
  reject("", SUTS_SLDF_ERR_BAD_TAG);
  reject(" ", SUTS_SLDF_ERR_BAD_TAG);
  reject("not a tag", SUTS_SLDF_ERR_BAD_TAG);
  reject("not-a-tag!", SUTS_SLDF_ERR_BAD_TAG);
  reject("-", SUTS_SLDF_ERR_BAD_TAG);
  reject("_", SUTS_SLDF_ERR_BAD_TAG);
  reject("-en", SUTS_SLDF_ERR_BAD_TAG);
  reject("en-", SUTS_SLDF_ERR_BAD_TAG);
  reject("en--US", SUTS_SLDF_ERR_BAD_TAG);
  reject("en-U", SUTS_SLDF_ERR_BAD_TAG);
  reject("1en", SUTS_SLDF_ERR_BAD_TAG);
  reject("en-US-", SUTS_SLDF_ERR_BAD_TAG);
  reject("en_US.UTF-8", SUTS_SLDF_ERR_BAD_TAG);
  reject("root_XX", SUTS_SLDF_ERR_BAD_TAG);
  assert(sldf_supplemental_likely_subtags(NULL, (char[64]){0}, 64u) ==
         SUTS_SLDF_ERR_INVALID_ARG);
  assert(sldf_supplemental_likely_subtags("en", NULL, 64u) ==
         SUTS_SLDF_ERR_INVALID_ARG);

  /* invalid tags vs output overflow distinction: output `en-Latn-US`, len=10 */
  {
    char out[4];
    assert(sldf_supplemental_likely_subtags("en", out, 0u) ==
           SUTS_SLDF_ERR_OVERFLOW);
    assert(sldf_supplemental_likely_subtags("en", out, 1u) ==
           SUTS_SLDF_ERR_OVERFLOW);
    assert(sldf_supplemental_likely_subtags("en", out, 4u) ==
           SUTS_SLDF_ERR_OVERFLOW);
  }
  {
    char out[10];
    assert(sldf_supplemental_likely_subtags("en", out, sizeof(out)) ==
           SUTS_SLDF_ERR_OVERFLOW);
  }
  {
    char out[11];
    assert(sldf_supplemental_likely_subtags("en", out, sizeof(out)) ==
           SUTS_SLDF_OK);
    assert(strcmp(out, "en-Latn-US") == 0);
  }

  { /* Phase 6 weekData: merged effective CLDR records (156 territories). */
    const sldf_week_data_t *w;
    const sldf_week_data_t *world;
    assert(sldf_supplemental_week_data_count() == 156u);
    assert(sldf_supplemental_week_data_at(0) != NULL);
    assert(sldf_supplemental_week_data_at(156u) == NULL);
    assert(sldf_supplemental_week_data_at(9999u) == NULL);
    world = sldf_supplemental_week_data_exact("001");
    assert(world != NULL);
    assert(world->first_day == SUTS_SLDF_WEEKDAY_MONDAY);
    assert(world->min_days == 1u);
    assert(world->weekend_start == SUTS_SLDF_WEEKDAY_SATURDAY);
    assert(world->weekend_end == SUTS_SLDF_WEEKDAY_SUNDAY);
    assert(world->has_first_day && world->has_min_days &&
           world->has_weekend_start && world->has_weekend_end);
    w = sldf_supplemental_week_data_exact("US");
    assert(w && w->first_day == SUTS_SLDF_WEEKDAY_SUNDAY && w->min_days == 1u &&
           w->weekend_start == SUTS_SLDF_WEEKDAY_SATURDAY &&
           w->weekend_end == SUTS_SLDF_WEEKDAY_SUNDAY);
    w = sldf_supplemental_week_data_exact("de");
    assert(w && strcmp(w->territory, "DE") == 0 &&
           w->first_day == SUTS_SLDF_WEEKDAY_MONDAY && w->min_days == 4u);
    w = sldf_supplemental_week_data_exact("GB");
    assert(w && w->first_day == SUTS_SLDF_WEEKDAY_MONDAY); /* primary, not alt variant */
    w = sldf_supplemental_week_data_exact("AF");
    assert(w && w->first_day == SUTS_SLDF_WEEKDAY_SATURDAY &&
           w->weekend_start == SUTS_SLDF_WEEKDAY_THURSDAY &&
           w->weekend_end == SUTS_SLDF_WEEKDAY_FRIDAY &&
           w->min_days == 1u); /* min-days inherited from 001 */
    assert(sldf_supplemental_week_data_exact("ZZ") == NULL);
    assert(sldf_supplemental_week_data_exact(NULL) == NULL);
    assert(sldf_supplemental_week_data_exact("") == NULL);
    assert(sldf_supplemental_week_data_exact("U") == NULL);
    assert(sldf_supplemental_week_data_exact("USAA") == NULL);
    assert(sldf_supplemental_week_data_exact("U$") == NULL);
    assert(sldf_supplemental_week_data_for_locale("root") == world);
    assert(sldf_supplemental_week_data_for_locale("en") == world);
    assert(sldf_supplemental_week_data_for_locale("en-US") ==
           sldf_supplemental_week_data_exact("US"));
    assert(sldf_supplemental_week_data_for_locale("EN_us") ==
           sldf_supplemental_week_data_exact("US"));
    assert(sldf_supplemental_week_data_for_locale("de-DE") ==
           sldf_supplemental_week_data_exact("DE"));
    assert(sldf_supplemental_week_data_for_locale("zz-ZZ") == world);
    assert(sldf_supplemental_week_data_for_locale(NULL) == NULL);
    assert(sldf_supplemental_week_data_for_locale("") == NULL);
    assert(sldf_supplemental_week_data_for_locale("not a tag") == NULL);
    { /* generated week records sorted by territory */
      const sldf_week_data_t *p = sldf_supplemental_week_data_at(0);
      size_t k;
      for (k = 1u; k < sldf_supplemental_week_data_count(); k++) {
        const sldf_week_data_t *c = sldf_supplemental_week_data_at(k);
        assert(strcmp(p->territory, c->territory) < 0);
        p = c;
      }
    }
  }

  { /* Phase 6 weekOfPreference: exact canonical, language, then und. */
    const sldf_week_preference_t *pref;
    assert(sldf_supplemental_week_preference_count() == 74u);
    assert(sldf_supplemental_week_preference_at(0) != NULL);
    assert(sldf_supplemental_week_preference_at(74u) == NULL);
    pref = sldf_supplemental_week_preference_exact("und");
    assert(pref && strcmp(pref->ordering, "weekOfYear") == 0);
    pref = sldf_supplemental_week_preference_exact("EN_us");
    assert(pref == NULL); /* exact is canonical-machine locale en-US, not listed */
    pref = sldf_supplemental_week_preference_for_locale("en_US");
    assert(pref && strcmp(pref->locale, "en") == 0);
    assert(strcmp(pref->ordering, "weekOfDate weekOfMonth") == 0);
    pref = sldf_supplemental_week_preference_for_locale("de-DE");
    assert(pref && strcmp(pref->locale, "de") == 0);
    assert(strcmp(pref->ordering,
                  "weekOfDate weekOfMonth weekOfInterval") == 0);
    pref = sldf_supplemental_week_preference_exact("zh_TW");
    assert(pref && strcmp(pref->locale, "zh-TW") == 0);
    assert(strcmp(pref->ordering, "weekOfYear weekOfDate weekOfMonth") == 0);
    pref = sldf_supplemental_week_preference_for_locale("fr-FR");
    assert(pref && strcmp(pref->ordering, "weekOfDate") == 0);
    assert(sldf_supplemental_week_preference_for_locale("xx-YY") ==
           sldf_supplemental_week_preference_exact("und"));
    assert(sldf_supplemental_week_preference_for_locale("root") ==
           sldf_supplemental_week_preference_exact("und"));
    assert(sldf_supplemental_week_preference_exact(NULL) == NULL);
    assert(sldf_supplemental_week_preference_exact("") == NULL);
    assert(sldf_supplemental_week_preference_exact("not a tag") == NULL);
    assert(sldf_supplemental_week_preference_for_locale(NULL) == NULL);
    assert(sldf_supplemental_week_preference_for_locale("not a tag") == NULL);
    {
      const sldf_week_preference_t *p = sldf_supplemental_week_preference_at(0);
      size_t k;
      for (k = 1u; k < sldf_supplemental_week_preference_count(); k++) {
        const sldf_week_preference_t *c =
            sldf_supplemental_week_preference_at(k);
        assert(strcmp(p->locale, c->locale) < 0);
        p = c;
      }
    }
  }

  { /* Phase 6 numbering-system metadata. */
    const sldf_numbering_system_info_t *ns;
    assert(sldf_supplemental_numbering_system_count() == 97u);
    assert(sldf_supplemental_numbering_system_at(0) != NULL);
    assert(sldf_supplemental_numbering_system_at(97u) == NULL);
    ns = sldf_supplemental_numbering_system_exact("latn");
    assert(ns && ns->type == SUTS_SLDF_NUMBERING_SYSTEM_NUMERIC);
    assert(ns->digits && strcmp(ns->digits, "0123456789") == 0);
    assert(ns->rules == NULL);
    ns = sldf_supplemental_numbering_system_exact("LATN");
    assert(ns && strcmp(ns->id, "latn") == 0);
    ns = sldf_supplemental_numbering_system_exact("arab");
    assert(ns && ns->digits &&
           strcmp(ns->digits, "٠١٢٣٤٥٦٧٨٩") == 0);
    ns = sldf_supplemental_numbering_system_exact("armn");
    assert(ns && ns->type == SUTS_SLDF_NUMBERING_SYSTEM_ALGORITHMIC);
    assert(ns->digits == NULL && ns->rules &&
           strcmp(ns->rules, "armenian-upper") == 0);
    ns = sldf_supplemental_numbering_system_exact("hebr");
    assert(ns && ns->rules && strcmp(ns->rules, "hebrew") == 0);
    assert(sldf_supplemental_numbering_system_exact("bogus") == NULL);
    assert(sldf_supplemental_numbering_system_exact(NULL) == NULL);
    assert(sldf_supplemental_numbering_system_exact("") == NULL);
    {
      const sldf_numbering_system_info_t *p =
          sldf_supplemental_numbering_system_at(0);
      size_t k;
      for (k = 1u; k < sldf_supplemental_numbering_system_count(); k++) {
        const sldf_numbering_system_info_t *c =
            sldf_supplemental_numbering_system_at(k);
        assert(strcmp(p->id, c->id) < 0);
        p = c;
      }
    }
  }

  { /* Phase 6 currency fractions. */
    const sldf_currency_fraction_t *cu;
    assert(sldf_supplemental_currency_fraction_count() == 76u);
    assert(sldf_supplemental_currency_fraction_at(0) != NULL);
    assert(sldf_supplemental_currency_fraction_at(76u) == NULL);
    cu = sldf_supplemental_currency_fraction_exact("JPY");
    assert(cu && cu->digits == 0u && cu->rounding == 0u);
    cu = sldf_supplemental_currency_fraction_exact("bhd");
    assert(cu && strcmp(cu->code, "BHD") == 0 && cu->digits == 3u);
    cu = sldf_supplemental_currency_fraction_exact("CHF");
    assert(cu && cu->digits == 2u && cu->has_cash_rounding &&
           cu->cash_rounding == 5u);
    assert(sldf_supplemental_currency_fraction_exact("USD") == NULL);
    cu = sldf_supplemental_currency_fraction_for_code("USD");
    assert(cu && strcmp(cu->code, "DEFAULT") == 0 && cu->digits == 2u);
    cu = sldf_supplemental_currency_fraction_for_code("JPY");
    assert(cu && strcmp(cu->code, "JPY") == 0 && cu->digits == 0u);
    assert(sldf_supplemental_currency_fraction_exact(NULL) == NULL);
    assert(sldf_supplemental_currency_fraction_exact("") == NULL);
    assert(sldf_supplemental_currency_fraction_exact("US1") == NULL);
    assert(sldf_supplemental_currency_fraction_for_code(NULL) ==
           sldf_supplemental_currency_fraction_exact("DEFAULT"));
    {
      const sldf_currency_fraction_t *p =
          sldf_supplemental_currency_fraction_at(0);
      size_t k;
      for (k = 1u; k < sldf_supplemental_currency_fraction_count(); k++) {
        const sldf_currency_fraction_t *c =
            sldf_supplemental_currency_fraction_at(k);
        assert(strcmp(p->code, c->code) < 0);
        p = c;
      }
    }
  }

  { /* Phase 6 timeData hour-cycle preferences. */
    const sldf_hour_cycle_t *hc;
    assert(sldf_supplemental_hour_cycle_count() == 277u);
    assert(sldf_supplemental_hour_cycle_at(0) != NULL);
    assert(sldf_supplemental_hour_cycle_at(277u) == NULL);
    hc = sldf_supplemental_hour_cycle_exact("001");
    assert(hc && strcmp(hc->preferred, "H") == 0 &&
           strcmp(hc->allowed, "H h") == 0);
    hc = sldf_supplemental_hour_cycle_exact("us");
    assert(hc && strcmp(hc->key, "US") == 0 &&
           strcmp(hc->preferred, "h") == 0 &&
           strcmp(hc->allowed, "h hb H hB") == 0);
    hc = sldf_supplemental_hour_cycle_exact("JP");
    assert(hc && strcmp(hc->allowed, "H K h") == 0);
    hc = sldf_supplemental_hour_cycle_exact("en_IL");
    assert(hc && strcmp(hc->key, "en-IL") == 0 &&
           strcmp(hc->allowed, "H h hb hB") == 0);
    assert(sldf_supplemental_hour_cycle_exact("ZZ") == NULL);
    assert(sldf_supplemental_hour_cycle_exact(NULL) == NULL);
    assert(sldf_supplemental_hour_cycle_exact("") == NULL);
    assert(sldf_supplemental_hour_cycle_for_locale("en-US") ==
           sldf_supplemental_hour_cycle_exact("US"));
    assert(sldf_supplemental_hour_cycle_for_locale("de-DE") ==
           sldf_supplemental_hour_cycle_exact("DE"));
    assert(sldf_supplemental_hour_cycle_for_locale("en_IL") ==
           sldf_supplemental_hour_cycle_exact("en-IL"));
    assert(sldf_supplemental_hour_cycle_for_locale("root") ==
           sldf_supplemental_hour_cycle_exact("001"));
    assert(sldf_supplemental_hour_cycle_for_locale("xx-YY") ==
           sldf_supplemental_hour_cycle_exact("001"));
    assert(sldf_supplemental_hour_cycle_for_locale(NULL) == NULL);
    assert(sldf_supplemental_hour_cycle_for_locale("not a tag") == NULL);
    {
      const sldf_hour_cycle_t *p = sldf_supplemental_hour_cycle_at(0);
      size_t k;
      for (k = 1u; k < sldf_supplemental_hour_cycle_count(); k++) {
        const sldf_hour_cycle_t *c = sldf_supplemental_hour_cycle_at(k);
        assert(strcmp(p->key, c->key) < 0);
        p = c;
      }
    }
  }

  { /* Phase 6 calendar preferences by territory. */
    const sldf_calendar_preference_t *cp;
    assert(sldf_supplemental_calendar_preference_count() == 52u);
    assert(sldf_supplemental_calendar_preference_at(0) != NULL);
    assert(sldf_supplemental_calendar_preference_at(52u) == NULL);
    cp = sldf_supplemental_calendar_preference_exact("001");
    assert(cp && strcmp(cp->ordering, "gregorian") == 0);
    cp = sldf_supplemental_calendar_preference_exact("th");
    assert(cp && strcmp(cp->ordering, "buddhist gregorian") == 0);
    cp = sldf_supplemental_calendar_preference_exact("AF");
    assert(cp && strncmp(cp->ordering, "persian ", 8u) == 0);
    assert(sldf_supplemental_calendar_preference_exact("US") == NULL);
    cp = sldf_supplemental_calendar_preference_for_locale("en-US");
    assert(cp && strcmp(cp->territory, "001") == 0);
    cp = sldf_supplemental_calendar_preference_for_locale("th-TH");
    assert(cp && strcmp(cp->territory, "TH") == 0);
    assert(sldf_supplemental_calendar_preference_for_locale("root") ==
           sldf_supplemental_calendar_preference_exact("001"));
    assert(sldf_supplemental_calendar_preference_exact(NULL) == NULL);
    assert(sldf_supplemental_calendar_preference_exact("") == NULL);
    assert(sldf_supplemental_calendar_preference_for_locale(NULL) == NULL);
    assert(sldf_supplemental_calendar_preference_for_locale("not a tag") ==
           NULL);
    {
      const sldf_calendar_preference_t *p =
          sldf_supplemental_calendar_preference_at(0);
      size_t k;
      for (k = 1u; k < sldf_supplemental_calendar_preference_count(); k++) {
        const sldf_calendar_preference_t *c =
            sldf_supplemental_calendar_preference_at(k);
        assert(strcmp(p->territory, c->territory) < 0);
        p = c;
      }
    }
  }

  { /* Phase 6 territory containment (official, transitive). */
    assert(sldf_supplemental_territory_contains_count() == 1219u);
    assert(sldf_supplemental_territory_contains_at(0) != NULL);
    assert(sldf_supplemental_territory_contains_at(1219u) == NULL);
    assert(sldf_supplemental_territory_contains("001", "US"));
    assert(sldf_supplemental_territory_contains("001", "DE"));
    assert(sldf_supplemental_territory_contains("150", "DE"));
    assert(sldf_supplemental_territory_contains("019", "US"));
    assert(!sldf_supplemental_territory_contains("US", "DE"));
    assert(!sldf_supplemental_territory_contains("US", "US"));
    assert(!sldf_supplemental_territory_contains("001", "001"));
    assert(!sldf_supplemental_territory_contains("001", "ZZ"));
    assert(sldf_supplemental_territory_contains("001", "us"));
    assert(!sldf_supplemental_territory_contains(NULL, "US"));
    assert(!sldf_supplemental_territory_contains("001", NULL));
    assert(!sldf_supplemental_territory_contains("", "US"));
    assert(!sldf_supplemental_territory_contains("001", "not a code"));
    {
      const sldf_territory_contains_t *p =
          sldf_supplemental_territory_contains_at(0);
      size_t k;
      for (k = 1u; k < sldf_supplemental_territory_contains_count(); k++) {
        const sldf_territory_contains_t *c =
            sldf_supplemental_territory_contains_at(k);
        int t = strcmp(p->ancestor, c->ancestor);
        if (t == 0)
          t = strcmp(p->descendant, c->descendant);
        assert(t < 0);
        p = c;
      }
    }
  }

  printf("All SUTS-003 Phase 6 Supplemental tests passed.\n");
  return 0;
}
