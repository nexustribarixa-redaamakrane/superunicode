/* SUTS-003 Phase 9 MessageFormat tests. */
#include "suts/suts_sldf_messageformat.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static sldf_messageformat_arg_t arg(const char *name, const char *value,
                                    sucs_ex_char_t *scratch, size_t cap) {
  size_t n = strlen(value);
  size_t i;
  sldf_messageformat_arg_t a;
  if (n > cap)
    n = cap;
  for (i = 0u; i < n; i++)
    scratch[i] = (sucs_ex_char_t)(unsigned char)value[i];
  a.name = name;
  a.value = scratch;
  a.value_length = n;
  return a;
}
static sldf_messageformat_arg_t empty(const char *name) {
  sldf_messageformat_arg_t a;
  a.name = name;
  a.value = NULL;
  a.value_length = 0u;
  return a;
}
static void expect(const char *locale, const char *id,
                   const sldf_messageformat_arg_t *args, size_t arg_count,
                   const char *want) {
  sucs_ex_char_t out[512];
  size_t n = 0u, i;
  char got[512];
  assert(sldf_messageformat_format(locale, id, args, arg_count, out, 512u,
                                   &n) == SUTS_SLDF_OK);
  if (n >= sizeof(got))
    n = sizeof(got) - 1u;
  for (i = 0u; i < n; i++)
    got[i] = (char)out[i];
  got[n] = '\0';
  if (strcmp(got, want) != 0) {
    fprintf(stderr, "%s/%s got '%s' wanted '%s'\n", locale, id, got, want);
    assert(0);
  }
}
static int record_cmp(const sldf_messageformat_record_t *a,
                      const sldf_messageformat_record_t *b) {
  int t = strcmp(a->tag, b->tag);
  if (t)
    return t;
  return strcmp(a->id, b->id);
}

int main(void) {
  sucs_ex_char_t name[32], os[32], formality[32];
  sldf_messageformat_arg_t args[3];
  sucs_ex_char_t out[32];
  size_t n = 0u, i;
  const sldf_messageformat_record_t *prev;
  args[0] = arg("name", "Robert", name, 32);
  args[1] = arg("os", "windows", os, 32);
  args[2] = arg("formality", "formal", formality, 32);
  assert(strcmp(sldf_messageformat_version_string(), "1.0.0") == 0);
  assert(strcmp(sldf_messageformat_schema_version(), "1.0") == 0);
  assert(sldf_messageformat_data_version()[0]);
  assert(sldf_messageformat_registry_count() == 17u);
  assert(sldf_messageformat_record_at(0) != NULL);
  assert(sldf_messageformat_record_at(sldf_messageformat_registry_count()) ==
         NULL);
  assert(sldf_messageformat_registry_validate() == SUTS_SLDF_OK);
  prev = sldf_messageformat_record_at(0);
  for (i = 1u; i < sldf_messageformat_registry_count(); i++) {
    const sldf_messageformat_record_t *cur = sldf_messageformat_record_at(i);
    assert(record_cmp(prev, cur) < 0);
    prev = cur;
  }
  assert(sldf_messageformat_record_exact("root", "welcome") != NULL);
  assert(sldf_messageformat_record_exact("root", "no-such") == NULL);
  assert(sldf_messageformat_record_exact("root", "") == NULL);
  assert(sldf_messageformat_record_exact(NULL, "welcome") == NULL);
  assert(sldf_messageformat_record("en-US", "welcome") != NULL);
  assert(sldf_messageformat_record("EN_US", "welcome") != NULL);
  expect("root", "welcome", NULL, 0u, "Hello!");
  expect("en", "welcome", NULL, 0u, "Welcome!");
  expect("en-US", "welcome", NULL, 0u, "Welcome!");
  expect("EN_US", "welcome", NULL, 0u, "Welcome!");
  expect("zz", "welcome", NULL, 0u, "Hello!");
  expect("en", "user", args, 3u, "Hello, Robert!");
  expect("en", "user", NULL, 0u, "Hello, !");
  expect("root", "user", args, 3u, "Hello Robert");
  expect("en", "os", args, 3u, "Settings"); /* exact `windows` match */
  {
    sldf_messageformat_arg_t other[1];
    sucs_ex_char_t scratch[32];
    other[0] = arg("os", "mac", scratch, 32);
    expect("en", "os", other, 1u, "Preferences");
    other[0] = arg("os", "linux", scratch, 32);
    expect("en", "os", other, 1u, "Preferences");
    /* MF2 literal key: |*| is a literal asterisk, not the fallback. */
    other[0] = arg("os", "*", scratch, 32);
    expect("en", "os-literal", other, 1u, "Literal star");
    other[0] = arg("os", "mac", scratch, 32);
    expect("en", "os-literal", other, 1u, "Fallback");
    /* .input declarations bind before .match / quoted bodies. */
    other[0] = arg("os", "windows", scratch, 32);
    expect("en", "input-match", other, 1u, "Settings");
    other[0] = arg("os", "mac", scratch, 32);
    expect("en", "input-match", other, 1u, "Preferences");
    expect("en", "input-quoted", args, 3u, "Hello, Robert!");
    expect("en", "input-quoted", NULL, 0u, "Hello, !");
    /* .local bindings: variable alias and literal. */
    other[0] = arg("platform", "windows", scratch, 32);
    expect("en", "local-match", other, 1u, "Settings");
    other[0] = arg("platform", "mac", scratch, 32);
    expect("en", "local-match", other, 1u, "Preferences");
    expect("en", "local-literal", NULL, 0u, "Hello");
    expect("en", "literal-placeholder", args, 3u, "Say hello to Robert.");
    expect("en", "named", args, 3u, "Name: Robert");
    { /* multi-selector: ordered first-match, per-position * */
      sldf_messageformat_arg_t ma[2];
      sucs_ex_char_t mos[32], mfor[32];
      ma[0] = arg("os", "windows", mos, 32);
      ma[1] = arg("formality", "formal", mfor, 32);
      expect("en", "multi", ma, 2u, "Settings formal");
      ma[1] = arg("formality", "other", mfor, 32);
      expect("en", "multi", ma, 2u, "Settings");
      ma[0] = arg("os", "mac", mos, 32);
      ma[1] = arg("formality", "formal", mfor, 32);
      expect("en", "multi", ma, 2u, "Formal");
      ma[1] = arg("formality", "other", mfor, 32);
      expect("en", "multi", ma, 2u, "Preferences");
    }
    {
      sldf_messageformat_arg_t ca[1];
      sucs_ex_char_t cscratch[32];
      ca[0] = arg("count", "1234.5", cscratch, 32);
      expect("en", "count", ca, 1u, "Items: 1,234.5");
      ca[0] = arg("count", "not-a-number", cscratch, 32);
      expect("en", "count", ca, 1u, "Items: ");
    }
  }
  {
    sldf_messageformat_arg_t choice[2];
    sucs_ex_char_t scratch[32];
    choice[0] = arg("name", "Robert", name, 32);
    choice[1] = arg("formality", "formal", scratch, 32);
    expect("en", "greeting", choice, 2u, "Good day, Robert.");
    choice[1] = arg("formality", "informal", scratch, 32);
    expect("en", "greeting", choice, 2u, "Hi, Robert.");
    choice[1] = arg("formality", "other", scratch, 32);
    expect("en", "greeting", choice, 2u, "Hello, Robert.");
  }
  expect("en", "escaped", NULL, 0u, "{not a placeholder} \\ { }");
  expect("en", "quoted", args, 3u, "Hello, Robert!");
  expect("en", "quoted", NULL, 0u, "Hello, !");
  assert(sldf_messageformat_format(NULL, "welcome", NULL, 0u, out, 32u, &n) ==
         SUTS_SLDF_ERR_INVALID_ARG);
  assert(sldf_messageformat_format("en", NULL, NULL, 0u, out, 32u, &n) ==
         SUTS_SLDF_ERR_INVALID_ARG);
  assert(sldf_messageformat_format("en", "welcome", NULL, 0u, NULL, 32u, &n) ==
         SUTS_SLDF_ERR_INVALID_ARG);
  assert(sldf_messageformat_format("en", "welcome", NULL, 0u, out, 32u, NULL) ==
         SUTS_SLDF_ERR_INVALID_ARG);
  assert(sldf_messageformat_format("en", "welcome", NULL, 1u, out, 32u, &n) ==
         SUTS_SLDF_ERR_INVALID_ARG);
  assert(sldf_messageformat_format("", "welcome", NULL, 0u, out, 32u, &n) ==
         SUTS_SLDF_ERR_BAD_TAG);
  assert(sldf_messageformat_format("not a tag", "welcome", NULL, 0u, out, 32u,
                                   &n) == SUTS_SLDF_ERR_BAD_TAG);
  assert(sldf_messageformat_format("en--US", "welcome", NULL, 0u, out, 32u,
                                   &n) == SUTS_SLDF_ERR_BAD_TAG);
  assert(sldf_messageformat_format("en", "no-such", NULL, 0u, out, 32u, &n) ==
         SUTS_SLDF_NOT_FOUND);
  assert(sldf_messageformat_format("en", "", NULL, 0u, out, 32u, &n) ==
         SUTS_SLDF_ERR_BAD_TAG);
  { /* `Welcome!` output length=8; no NUL reservation. */
    sucs_ex_char_t exact[9];
    size_t got = 0u;
    size_t k;
    for (k = 0u; k < sizeof(exact) / sizeof(exact[0]); k++)
      exact[k] = (sucs_ex_char_t)'X';
    assert(sldf_messageformat_format("en", "welcome", NULL, 0u, exact, 7u,
                                     &n) == SUTS_SLDF_ERR_OVERFLOW);
    assert(sldf_messageformat_format("en", "welcome", NULL, 0u, exact, 8u,
                                     &got) == SUTS_SLDF_OK);
    assert(got == 8u && exact[8] == (sucs_ex_char_t)'X');
  }
  { /* output + out_len unchanged on error */
    sucs_ex_char_t sentinel[4];
    size_t old_n = 123u;
    sentinel[0] = sentinel[1] = sentinel[2] = sentinel[3] = (sucs_ex_char_t)'X';
    assert(sldf_messageformat_format("en", "welcome", NULL, 0u, sentinel, 1u,
                                     &old_n) == SUTS_SLDF_ERR_OVERFLOW);
    assert(old_n == 123u);
    assert(sentinel[0] == (sucs_ex_char_t)'X');
  }
  {
    sldf_messageformat_arg_t e = empty("x");
    assert(sldf_messageformat_format("en", "welcome", &e, 1u, out, 32u, &n) ==
           SUTS_SLDF_OK); /* empty value is valid */
    e.value = NULL;
    e.value_length = 1u;
    assert(sldf_messageformat_format("en", "welcome", &e, 1u, out, 32u, &n) ==
           SUTS_SLDF_ERR_INVALID_ARG);
    e.value_length = 0u;
    { /* duplicate args */
      sldf_messageformat_arg_t dup[2];
      dup[0] = empty("x");
      dup[1] = empty("x");
      assert(sldf_messageformat_format("en", "welcome", dup, 2u, out, 32u,
                                       &n) == SUTS_SLDF_ERR_INVALID_ARG);
    }
  }
  printf("All SUTS-003 Phase 9 MessageFormat tests passed.\n");
  return 0;
}
