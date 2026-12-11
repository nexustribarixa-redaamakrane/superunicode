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

  printf("All SUTS-003 Phase 6 Supplemental tests passed.\n");
  return 0;
}
