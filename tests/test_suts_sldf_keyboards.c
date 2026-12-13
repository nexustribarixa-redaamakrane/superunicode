/* SUTS-003 Phase 7 Keyboards tests. */
#include "suts/suts_sldf_keyboards.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void expect_key(const char *locale, const char *kb, const char *layer,
                       const char *key, sucs_ex_char_t want) {
  sucs_ex_char_t out[8];
  size_t n = 99u;
  memset(out, 0, sizeof(out));
  assert(sldf_keyboard_press(locale, kb, layer, key, out, 8u, &n) ==
         SUTS_SLDF_OK);
  assert(n == 1u);
  assert(out[0] == want);
}
static void reject(const char *tag, const char *kb, const char *layer,
                   const char *key, suts_sldf_status_t st) {
  sucs_ex_char_t out[8];
  size_t n = 0u;
  assert(sldf_keyboard_press(tag, kb, layer, key, out, 8u, &n) == st);
}

static int mapping_cmp(const sldf_keyboard_mapping_t *a,
                       const sldf_keyboard_mapping_t *b) {
  int t = strcmp(a->tag, b->tag);
  if (t)
    return t;
  t = strcmp(a->keyboard, b->keyboard);
  if (t)
    return t;
  t = strcmp(a->layer, b->layer);
  if (t)
    return t;
  return strcmp(a->key, b->key);
}

int main(void) {
  size_t i;
  const sldf_keyboard_record_t *record;
  const sldf_keyboard_mapping_t *prev;
  const sldf_keyboard_mapping_t *cur;

  assert(strcmp(sldf_keyboards_version_string(), "1.0.0") == 0);
  assert(strcmp(sldf_keyboards_schema_version(), "1.0") == 0);
  assert(sldf_keyboards_data_version()[0] != '\0');
  assert(sldf_keyboard_registry_count() == 3u);
  assert(sldf_keyboard_mapping_count() == 96u);
  assert(sldf_keyboard_record_at(0) != NULL &&
         strcmp(sldf_keyboard_record_at(0)->tag, "de") == 0);
  assert(sldf_keyboard_record_at(1u) != NULL &&
         strcmp(sldf_keyboard_record_at(1u)->tag, "fr") == 0);
  assert(sldf_keyboard_record_at(2u) != NULL &&
         strcmp(sldf_keyboard_record_at(2u)->tag, "root") == 0);
  assert(sldf_keyboard_record_at(3u) == NULL);
  assert(sldf_keyboard_mapping_at(0) != NULL);
  assert(sldf_keyboard_mapping_at(sldf_keyboard_mapping_count()) == NULL);
  assert(sldf_keyboard_registry_validate() == SUTS_SLDF_OK);

  record = sldf_keyboard_record_exact("root", "standard");
  assert(record != NULL && strcmp(record->tag, "root") == 0);
  assert(sldf_keyboard_record_exact("root", "other") == NULL);
  record = sldf_keyboard_record("en-US", NULL);
  assert(record != NULL && strcmp(record->tag, "root") == 0);

  prev = sldf_keyboard_mapping_at(0);
  for (i = 1u; i < sldf_keyboard_mapping_count(); i++) {
    cur = sldf_keyboard_mapping_at(i);
    assert(mapping_cmp(prev, cur) < 0);
    prev = cur;
  }
  cur = sldf_keyboard_mapping_exact("root", "standard", "base", "a");
  assert(cur != NULL && cur->output_length == 1u &&
         cur->output[0] == (sucs_ex_char_t)'a');
  assert(sldf_keyboard_mapping_exact("root", "standard", "base",
                                     "no-such-key") == NULL);

  /* German QWERTZ sparse override + per-mapping Core inheritance. */
  expect_key("de", "standard", "base", "y", (sucs_ex_char_t)'z');
  expect_key("de", "standard", "base", "z", (sucs_ex_char_t)'y');
  expect_key("de", "standard", "shift", "y", (sucs_ex_char_t)'Z');
  expect_key("de", "standard", "shift", "z", (sucs_ex_char_t)'Y');
  expect_key("de-AT", "standard", "base", "y", (sucs_ex_char_t)'z');
  expect_key("de", "standard", "base", "a", (sucs_ex_char_t)'a'); /* root fallback per mapping */
  /* French AZERTY sparse letter override (QWERTY-position key names). */
  expect_key("fr", "standard", "base", "q", (sucs_ex_char_t)'a');
  expect_key("fr", "standard", "base", "w", (sucs_ex_char_t)'z');
  expect_key("fr", "standard", "base", "a", (sucs_ex_char_t)'q');
  expect_key("fr", "standard", "base", "z", (sucs_ex_char_t)'w');
  expect_key("fr-FR", "standard", "shift", "q", (sucs_ex_char_t)'A');
  expect_key("fr", "standard", "shift", "z", (sucs_ex_char_t)'W');
  expect_key("fr", "standard", "base", "e", (sucs_ex_char_t)'e'); /* root fallback */
  /* Layer fallback: unknown layer falls back to base within the locale. */
  expect_key("root", "standard", "alt", "a", (sucs_ex_char_t)'a');
  expect_key("de", "standard", "alt", "y", (sucs_ex_char_t)'z');
  expect_key("en", NULL, NULL, "a", (sucs_ex_char_t)'a');
  expect_key("en-US", "standard", "base", "z", (sucs_ex_char_t)'z');
  expect_key("EN_US", "standard", "shift", "a", (sucs_ex_char_t)'A');
  expect_key("en", "standard", "shift", "1", (sucs_ex_char_t)'!');
  expect_key("root", "standard", "shift", "0", (sucs_ex_char_t)')');
  expect_key("root", "standard", "base", "space", (sucs_ex_char_t)' ');
  expect_key("root", "standard", "shift", "space", (sucs_ex_char_t)' ');
  expect_key("root", "standard", "base", "enter", (sucs_ex_char_t)'\n');
  expect_key("root", "standard", "shift", "enter", (sucs_ex_char_t)'\n');
  expect_key("root", "standard", "base", "tab", (sucs_ex_char_t)'\t');
  expect_key("root", "standard", "base", "backspace", (sucs_ex_char_t)'\b');
  expect_key("de", "standard", "shift", "backspace", (sucs_ex_char_t)'\b');
  expect_key("root", "standard", "base", "escape", (sucs_ex_char_t)0x1Bu);
  expect_key("root", "standard", "base", "delete", (sucs_ex_char_t)0x7Fu);
  expect_key("root", "standard", "base", "0", (sucs_ex_char_t)'0');

  reject("root", "standard", "base", "no-such-key", SUTS_SLDF_NOT_FOUND);
  reject("root", "no-such-keyboard", "base", "a", SUTS_SLDF_NOT_FOUND);
  expect_key("root", "standard", "no-such-layer", "a",
             (sucs_ex_char_t)'a'); /* falls back to base layer */
  reject("", "standard", "base", "a", SUTS_SLDF_ERR_BAD_TAG);
  reject("not a tag", "standard", "base", "a", SUTS_SLDF_ERR_BAD_TAG);
  reject("en--US", "standard", "base", "a", SUTS_SLDF_ERR_BAD_TAG);

  assert(sldf_keyboard_press(NULL, NULL, NULL, "a", (sucs_ex_char_t[8]){0}, 8u,
                             &(size_t){0}) == SUTS_SLDF_ERR_INVALID_ARG);
  assert(sldf_keyboard_press("root", NULL, NULL, NULL, (sucs_ex_char_t[8]){0},
                             8u, &(size_t){0}) == SUTS_SLDF_ERR_INVALID_ARG);
  assert(sldf_keyboard_press("root", NULL, NULL, "a", NULL, 8u, &(size_t){0}) ==
         SUTS_SLDF_ERR_INVALID_ARG);
  assert(sldf_keyboard_press("root", NULL, NULL, "a", (sucs_ex_char_t[8]){0},
                             8u, NULL) == SUTS_SLDF_ERR_INVALID_ARG);
  assert(sldf_keyboard_press("root", NULL, NULL, "", (sucs_ex_char_t[8]){0}, 8u,
                             &(size_t){0}) == SUTS_SLDF_ERR_BAD_TAG);

  /* `a` needs one output unit; no NUL is reserved. Extra output units are
   * untouched. */
  {
    sucs_ex_char_t out[2];
    size_t n = 0u;
    out[0] = out[1] = (sucs_ex_char_t)'X';
    assert(sldf_keyboard_press("root", NULL, NULL, "a", out, 1u, &n) ==
           SUTS_SLDF_OK);
    assert(out[0] == (sucs_ex_char_t)'a' && out[1] == (sucs_ex_char_t)'X');
    out[0] = (sucs_ex_char_t)'X';
    assert(sldf_keyboard_press("root", NULL, NULL, "a", out, 0u, &n) ==
           SUTS_SLDF_ERR_OVERFLOW);
    assert(out[0] == (sucs_ex_char_t)'X');
  }

  { /* Generated unconditional transform rules (de digraphs). */
    sucs_ex_char_t in[8], outbuf[16];
    size_t on = 0u;
    assert(sldf_keyboard_transform_count() == 4u);
    in[0] = (sucs_ex_char_t)'a'; in[1] = (sucs_ex_char_t)'e';
    in[2] = (sucs_ex_char_t)'r'; in[3] = (sucs_ex_char_t)'o';
    assert(sldf_keyboard_transform("de", "standard", in, 4u, outbuf, 16u,
                                   &on) == SUTS_SLDF_OK);
    assert(on == 3u && outbuf[0] == (sucs_ex_char_t)0x00E4u &&
           outbuf[1] == (sucs_ex_char_t)'r' && outbuf[2] == (sucs_ex_char_t)'o');
    in[0] = (sucs_ex_char_t)'s'; in[1] = (sucs_ex_char_t)'s';
    assert(sldf_keyboard_transform("de-AT", "standard", in, 2u, outbuf, 16u,
                                   &on) == SUTS_SLDF_OK);
    assert(on == 1u && outbuf[0] == (sucs_ex_char_t)0x00DFu);
    /* root keyboard has no rules: identity */
    in[0] = (sucs_ex_char_t)'a'; in[1] = (sucs_ex_char_t)'e';
    assert(sldf_keyboard_transform("en", "standard", in, 2u, outbuf, 16u,
                                   &on) == SUTS_SLDF_OK);
    assert(on == 2u && outbuf[0] == (sucs_ex_char_t)'a');
    assert(sldf_keyboard_transform("de", "bogus", in, 2u, outbuf, 16u, &on) ==
           SUTS_SLDF_NOT_FOUND);
    assert(sldf_keyboard_transform(NULL, NULL, in, 2u, outbuf, 16u, &on) ==
           SUTS_SLDF_ERR_INVALID_ARG);
    assert(sldf_keyboard_transform("de", NULL, NULL, 1u, outbuf, 16u, &on) ==
           SUTS_SLDF_ERR_INVALID_ARG);
    on = 55u;
    outbuf[0] = (sucs_ex_char_t)'X';
    assert(sldf_keyboard_transform("de", NULL, in, 2u, outbuf, 0u, &on) ==
           SUTS_SLDF_ERR_OVERFLOW);
    assert(on == 55u && outbuf[0] == (sucs_ex_char_t)'X');
  }

  printf("All SUTS-003 Phase 7 Keyboards tests passed.\n");
  return 0;
}
