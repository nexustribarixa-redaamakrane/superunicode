/* SUTS-003 Phase 5 Collation tests. */
#include "suts/suts_sldf_collation.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static const sucs_ex_char_t *cp1(sucs_ex_char_t c, sucs_ex_char_t out[1]) {
  out[0] = c;
  return out;
}

int main(void) {
  sucs_ex_char_t a[1], b[1];
  suts_suca_weight_t scratch[256];
  int result = 0;
  suts_suca_key_t key;
  const sldf_collation_record_t *rec;

  assert(strcmp(sldf_collation_version_string(), "1.0.0") == 0);
  assert(strcmp(sldf_collation_data_version(), "1.0") == 0);
  assert(strcmp(sldf_collation_schema_version(), "1.0") == 0);
  assert(sldf_collation_registry_count() == 7u);
  assert(sldf_collation_record_at(0) != NULL);
  assert(sldf_collation_record_at(99) == NULL);
  assert(sldf_collation_registry_validate() == SUTS_SLDF_OK);

  rec = sldf_collation_record_exact("root", "standard");
  assert(rec != NULL);
  assert(rec->strength == 3u);
  assert(rec->normalization == 1u);
  assert(rec->has_normalization == 1u);
  rec = sldf_collation_record("en-US", "standard");
  assert(rec != NULL);
  /* Unknown type falls back per locale to `standard`, then inherited root. */
  rec = sldf_collation_record("fr", "search");
  assert(rec != NULL);
  assert(strcmp(rec->tag, "fr") == 0 || strcmp(rec->tag, "root") == 0);
  rec = sldf_collation_record("fr", "standard");
  assert(rec != NULL);
  assert(rec->backwards == 1u);
  assert(rec->has_backwards ==
         1u); /* per-field inheritance checked via ordering + generated `has_*`;
                 `strength` itself need not be local */
  rec = sldf_collation_record("de", "phonebook");
  assert(rec != NULL);
  assert(strcmp(rec->type, "phonebook") == 0);
  assert(rec->strength == 3u);
  assert(rec->has_strength == 1u);

  /* `de` phonebook inherits `standard` before root; requested type falls
   * back only to `standard`, then walks Core inheritance. */
  rec = sldf_collation_record("de", "phonebook");
  assert(strcmp(rec->tag, "de") == 0);

  cp1((sucs_ex_char_t)'a', a);
  cp1((sucs_ex_char_t)'b', b);
  assert(sldf_collation_compare("root", "standard", a, 1u, b, 1u, &result) ==
         SUTS_SLDF_OK);
  assert(result < 0);
  assert(sldf_collation_compare("en", NULL, a, 1u, b, 1u, &result) ==
         SUTS_SLDF_OK);
  assert(result < 0);
  assert(sldf_collation_compare("fr", "standard", a, 1u, b, 1u, &result) ==
         SUTS_SLDF_OK);
  assert(sldf_collation_compare(NULL, "standard", a, 1u, b, 1u, &result) ==
         SUTS_SLDF_ERR_INVALID_ARG);
  assert(sldf_collation_compare("en", "standard", NULL, 1u, b, 1u, &result) ==
         SUTS_SLDF_ERR_INVALID_ARG);
  assert(sldf_collation_compare("en", "standard", a, 1u, b, 1u, NULL) ==
         SUTS_SLDF_ERR_INVALID_ARG);

  { /* Phase 5 expansion: generated `numeric=true`; embedded integers order
       numerically. */
    sucs_ex_char_t num1[2], num2[3];
    num1[0] = (sucs_ex_char_t)'a';
    num1[1] = (sucs_ex_char_t)'2';
    num2[0] = (sucs_ex_char_t)'a';
    num2[1] = (sucs_ex_char_t)'1';
    num2[2] = (sucs_ex_char_t)'0';
    rec = sldf_collation_record_exact("en", "standard");
    assert(rec != NULL);
    assert(rec->numeric == 1u);
    assert(rec->has_numeric == 1u);
    assert(sldf_collation_compare("en", "standard", num1, 2u, num2, 3u,
                                  &result) == SUTS_SLDF_OK);
    assert(result < 0); /* a2 < a10 */
    num2[1] = (sucs_ex_char_t)'1';
    num2[2] = (sucs_ex_char_t)'1'; /* a11 */
    assert(sldf_collation_compare("en", "standard", num1, 2u, num2, 3u,
                                  &result) == SUTS_SLDF_OK);
    assert(result < 0); /* a2 < a11 */
    num1[1] = (sucs_ex_char_t)'1';
    num1[0] = (sucs_ex_char_t)'a'; /* a1 */
    assert(sldf_collation_compare("en", "standard", num1, 2u, num2, 3u,
                                  &result) == SUTS_SLDF_OK);
    assert(result < 0); /* a1 < a11 */
    assert(sldf_collation_compare("EN_us", "standard", num1, 2u, num2, 3u,
                                  &result) == SUTS_SLDF_OK);
    assert(result < 0); /* underscore + case canonicalization reaches en */
    { /* dictionary: secondary strength ignores case */
      sucs_ex_char_t lower[1], upper[1];
      lower[0] = (sucs_ex_char_t)'a';
      upper[0] = (sucs_ex_char_t)'A';
      rec = sldf_collation_record_exact("en", "dictionary");
      assert(rec != NULL);
      assert(rec->strength == 2u);
      assert(rec->has_strength == 1u);
      assert(sldf_collation_compare("en", "dictionary", lower, 1u, upper, 1u,
                                    &result) == SUTS_SLDF_OK);
      assert(result == 0);
      assert(sldf_collation_compare("en", "dictionary", lower, 1u, b, 1u,
                                    &result) == SUTS_SLDF_OK);
      assert(result < 0);
      /* search: primary strength (base letters only) */
      rec = sldf_collation_record_exact("en", "search");
      assert(rec != NULL && rec->strength == 1u && rec->has_strength == 1u);
      assert(sldf_collation_compare("en", "search", lower, 1u, upper, 1u,
                                    &result) == SUTS_SLDF_OK);
      assert(result == 0);
    }
    { /* decimal numeric runs: fraction compared with right zero-padding */
      sucs_ex_char_t d1[4] = {(sucs_ex_char_t)'a', (sucs_ex_char_t)'1',
                              (sucs_ex_char_t)'.', (sucs_ex_char_t)'5'};
      sucs_ex_char_t d2[5] = {(sucs_ex_char_t)'a', (sucs_ex_char_t)'1',
                              (sucs_ex_char_t)'.', (sucs_ex_char_t)'2',
                              (sucs_ex_char_t)'5'};
      assert(sldf_collation_compare("en", "standard", d1, 4u, d2, 5u,
                                    &result) == SUTS_SLDF_OK);
      assert(result > 0); /* 1.5 > 1.25 */
      d2[3] = (sucs_ex_char_t)'0';
      d2[4] = (sucs_ex_char_t)'5'; /* a1.05 < a1.5 */
      assert(sldf_collation_compare("en", "standard", d2, 5u, d1, 4u,
                                    &result) == SUTS_SLDF_OK);
      assert(result < 0);
    }
    { /* numeric runs use locale numbering-system digits (Arabic-Indic) */
      sucs_ex_char_t one[2] = {(sucs_ex_char_t)'a', (sucs_ex_char_t)0x0661u};
      sucs_ex_char_t ten[3] = {(sucs_ex_char_t)'a', (sucs_ex_char_t)0x0661u,
                               (sucs_ex_char_t)0x0660u};
      rec = sldf_collation_record_exact("ar", "standard");
      assert(rec != NULL && rec->numeric == 1u && rec->has_numeric == 1u);
      assert(sldf_collation_compare("ar-EG", "standard", one, 2u, ten, 3u,
                                    &result) == SUTS_SLDF_OK);
      assert(result < 0); /* Arabic-Indic 1 < 10 numerically */
    }
  }
  memset(&key, 0, sizeof(key));
  assert(sldf_collation_key("en", "standard", a, 1u, scratch, 256u, &key) ==
         SUTS_SLDF_OK);
  assert(key.length > 0u);
  assert(key.data == scratch);
  assert(key.capacity == 256u);
  memset(&key, 0, sizeof(key));
  assert(sldf_collation_key("en", "standard", a, 1u, scratch, 1u, &key) ==
         SUTS_SLDF_ERR_OVERFLOW);
  assert(sldf_collation_key("en", "standard", a, 1u, scratch, 256u, NULL) ==
         SUTS_SLDF_ERR_INVALID_ARG);

  { /* effective inherited options accessor */
    suts_suca_options_t opts;
    uint8_t numeric = 99u;
    assert(sldf_collation_options("en", "standard", &opts, &numeric) ==
           SUTS_SLDF_OK);
    assert(numeric == 1u);
    assert(opts.strength == SUTS_SUCA_STRENGTH_TERTIARY);
    assert(sldf_collation_options("en", "dictionary", &opts, &numeric) ==
           SUTS_SLDF_OK);
    assert(opts.strength == SUTS_SUCA_STRENGTH_SECONDARY);
    assert(numeric == 0u); /* dictionary record does not inherit en/standard numeric */
    assert(sldf_collation_options("fr", NULL, &opts, &numeric) == SUTS_SLDF_OK);
    assert(opts.backward_secondary);
    assert(numeric == 0u);
    assert(sldf_collation_options("ar-EG", "standard", &opts, &numeric) ==
           SUTS_SLDF_OK);
    assert(numeric == 1u);
    assert(sldf_collation_options(NULL, "standard", &opts, &numeric) ==
           SUTS_SLDF_ERR_INVALID_ARG);
    assert(sldf_collation_options("en", "standard", NULL, &numeric) ==
           SUTS_SLDF_ERR_INVALID_ARG);
    assert(sldf_collation_options("en", "standard", &opts, NULL) ==
           SUTS_SLDF_OK); /* numeric_out optional */
  }
  { /* numeric-aware keys (transformed digit runs through SUCA) */
    suts_suca_weight_t scratch1[256], scratch2[256];
    sucs_ex_char_t t2[2] = {(sucs_ex_char_t)'a', (sucs_ex_char_t)'2'};
    sucs_ex_char_t t10[3] = {(sucs_ex_char_t)'a', (sucs_ex_char_t)'1',
                             (sucs_ex_char_t)'0'};
    sucs_ex_char_t d15[4] = {(sucs_ex_char_t)'a', (sucs_ex_char_t)'1',
                             (sucs_ex_char_t)'.', (sucs_ex_char_t)'5'};
    sucs_ex_char_t d125[5] = {(sucs_ex_char_t)'a', (sucs_ex_char_t)'1',
                              (sucs_ex_char_t)'.', (sucs_ex_char_t)'2',
                              (sucs_ex_char_t)'5'};
    suts_suca_key_t k1, k2;
    assert(sldf_collation_key("en", "standard", t2, 2u, scratch1, 256u,
                              &k1) == SUTS_SLDF_OK);
    assert(sldf_collation_key("en", "standard", t10, 3u, scratch2, 256u,
                              &k2) == SUTS_SLDF_OK);
    assert(suts_suca_compare_keys(&k1, &k2) < 0); /* a2 < a10 as keys */
    assert(sldf_collation_key("en", "standard", d15, 4u, scratch1, 256u,
                              &k1) == SUTS_SLDF_OK);
    assert(sldf_collation_key("en", "standard", d125, 5u, scratch2, 256u,
                              &k2) == SUTS_SLDF_OK);
    assert(suts_suca_compare_keys(&k1, &k2) > 0); /* 1.5 > 1.25 as keys */
  }

  printf("All SUTS-003 Phase 5 Collation tests passed.\n");
  return 0;
}
