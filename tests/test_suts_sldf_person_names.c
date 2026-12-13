/* SUTS-003 Phase 8 PersonNames tests. */
#include "suts/suts_sldf_person_names.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static sldf_person_name_value_t ascii(const char *s, sucs_ex_char_t *scratch,
                                      size_t cap) {
  size_t n = strlen(s);
  size_t i;
  sldf_person_name_value_t v;
  if (n > cap)
    n = cap;
  for (i = 0u; i < n; i++)
    scratch[i] = (sucs_ex_char_t)(unsigned char)s[i];
  v.value = scratch;
  v.length = n;
  return v;
}
static sldf_person_name_value_t empty(void) {
  sldf_person_name_value_t v;
  v.value = NULL;
  v.length = 0u;
  return v;
}
static void
format_expect(const char *locale, const sldf_person_name_fields_t *f,
              sldf_person_name_order_t order, sldf_person_name_length_t length,
              sldf_person_name_usage_t usage,
              sldf_person_name_formality_t formality, const char *want) {
  sucs_ex_char_t out[512];
  size_t n = 0u, i;
  char got[512];
  assert(sldf_person_name_format(locale, f, order, length, usage, formality,
                                 out, 512u, &n) == SUTS_SLDF_OK);
  if (n >= sizeof(got))
    n = sizeof(got) - 1u;
  for (i = 0u; i < n; i++)
    got[i] = (char)out[i];
  got[n] = '\0';
  if (strcmp(got, want) != 0) {
    fprintf(stderr, "%s: got '%s', wanted '%s'\n", locale, got, want);
    assert(0);
  }
}
static void reject(const char *locale, suts_sldf_status_t st) {
  sldf_person_name_fields_t f;
  sucs_ex_char_t out[32];
  size_t n = 0u;
  memset(&f, 0, sizeof(f));
  assert(sldf_person_name_format(
             locale, &f, SLDF_PERSON_ORDER_GIVEN_FIRST,
             SLDF_PERSON_LENGTH_MEDIUM, SLDF_PERSON_USAGE_REFERRING,
             SLDF_PERSON_FORMALITY_FORMAL, out, 32u, &n) == st);
}
static int record_cmp(const sldf_person_name_record_t *a,
                      const sldf_person_name_record_t *b) {
  int t = strcmp(a->tag, b->tag);
  if (t)
    return t;
  if (a->order != b->order)
    return a->order < b->order ? -1 : 1;
  if (a->length != b->length)
    return a->length < b->length ? -1 : 1;
  if (a->usage != b->usage)
    return a->usage < b->usage ? -1 : 1;
  if (a->formality != b->formality)
    return a->formality < b->formality ? -1 : 1;
  return 0;
}

int main(void) {
  sldf_person_name_fields_t f;
  sucs_ex_char_t title[32], given[32], given2[32], surname[32], surname2[32],
      generation[32], credentials[32], informal[32], prefix[32], core[32];
  sucs_ex_char_t out[64];
  size_t n = 0u, i;
  const sldf_person_name_record_t *prev;
  memset(&f, 0, sizeof(f));
  f.title = ascii("Dr.", title, 32);
  f.given = ascii("Robert", given, 32);
  f.given2 = ascii("James", given2, 32);
  f.surname = ascii("Smith", surname, 32);
  f.surname2 = ascii("Jones", surname2, 32);
  f.generation = ascii("Jr.", generation, 32);
  f.credentials = ascii("MD", credentials, 32);
  f.given_informal = ascii("Bob", informal, 32);
  f.surname_prefix = ascii("van", prefix, 32);
  f.surname_core = ascii("Berg", core, 32);
  assert(strcmp(sldf_person_names_version_string(), "1.0.0") == 0);
  assert(strcmp(sldf_person_names_schema_version(), "1.0") == 0);
  assert(sldf_person_names_data_version()[0]);
  assert(sldf_person_name_registry_count() == 227u);
  assert(sldf_person_name_record_at(0) != NULL);
  assert(sldf_person_name_record_at(sldf_person_name_registry_count()) == NULL);
  assert(sldf_person_name_registry_validate() == SUTS_SLDF_OK);
  assert(sldf_person_name_record_at(0)->tag[0]);
  prev = sldf_person_name_record_at(0);
  for (i = 1u; i < sldf_person_name_registry_count(); i++) {
    const sldf_person_name_record_t *cur = sldf_person_name_record_at(i);
    assert(record_cmp(prev, cur) < 0);
    prev = cur;
  }
  assert(sldf_person_name_record("en", SLDF_PERSON_ORDER_GIVEN_FIRST,
                                 SLDF_PERSON_LENGTH_MEDIUM,
                                 SLDF_PERSON_USAGE_REFERRING,
                                 SLDF_PERSON_FORMALITY_FORMAL) != NULL);
  assert(sldf_person_name_record_exact("root", SLDF_PERSON_ORDER_GIVEN_FIRST,
                                       SLDF_PERSON_LENGTH_MEDIUM,
                                       SLDF_PERSON_USAGE_REFERRING,
                                       SLDF_PERSON_FORMALITY_FORMAL) != NULL);
  format_expect("en", &f, SLDF_PERSON_ORDER_GIVEN_FIRST,
                SLDF_PERSON_LENGTH_MEDIUM, SLDF_PERSON_USAGE_REFERRING,
                SLDF_PERSON_FORMALITY_FORMAL, "Robert J. Smith Jr., MD");
  format_expect("en-US", &f, SLDF_PERSON_ORDER_GIVEN_FIRST,
                SLDF_PERSON_LENGTH_MEDIUM, SLDF_PERSON_USAGE_REFERRING,
                SLDF_PERSON_FORMALITY_INFORMAL, "Bob Smith");
  format_expect("EN_US", &f, SLDF_PERSON_ORDER_GIVEN_FIRST,
                SLDF_PERSON_LENGTH_LONG, SLDF_PERSON_USAGE_ADDRESSING,
                SLDF_PERSON_FORMALITY_FORMAL, "Dr. Smith");
  format_expect("en", &f, SLDF_PERSON_ORDER_GIVEN_FIRST,
                SLDF_PERSON_LENGTH_SHORT, SLDF_PERSON_USAGE_ADDRESSING,
                SLDF_PERSON_FORMALITY_INFORMAL, "Bob");
  format_expect("en", &f, SLDF_PERSON_ORDER_GIVEN_FIRST,
                SLDF_PERSON_LENGTH_LONG, SLDF_PERSON_USAGE_MONOGRAM,
                SLDF_PERSON_FORMALITY_FORMAL, "RJS");
  format_expect("en", &f, SLDF_PERSON_ORDER_GIVEN_FIRST,
                SLDF_PERSON_LENGTH_LONG, SLDF_PERSON_USAGE_MONOGRAM,
                SLDF_PERSON_FORMALITY_INFORMAL, "BS");
  format_expect("en", &f, SLDF_PERSON_ORDER_SURNAME_FIRST,
                SLDF_PERSON_LENGTH_MEDIUM, SLDF_PERSON_USAGE_REFERRING,
                SLDF_PERSON_FORMALITY_INFORMAL, "Smith Bob");
  /* Converted CLDR ja surname-first patterns. */
  format_expect("ja", &f, SLDF_PERSON_ORDER_SURNAME_FIRST,
                SLDF_PERSON_LENGTH_LONG, SLDF_PERSON_USAGE_REFERRING,
                SLDF_PERSON_FORMALITY_FORMAL, "Smith James RobertDr.");
  format_expect("ja", &f, SLDF_PERSON_ORDER_SURNAME_FIRST,
                SLDF_PERSON_LENGTH_MEDIUM, SLDF_PERSON_USAGE_ADDRESSING,
                SLDF_PERSON_FORMALITY_FORMAL, "Smith RobertDr.");
  format_expect("ja", &f, SLDF_PERSON_ORDER_GIVEN_FIRST,
                SLDF_PERSON_LENGTH_SHORT, SLDF_PERSON_USAGE_ADDRESSING,
                SLDF_PERSON_FORMALITY_FORMAL, "SmithDr.");
  format_expect("ja", &f, SLDF_PERSON_ORDER_SURNAME_FIRST,
                SLDF_PERSON_LENGTH_LONG, SLDF_PERSON_USAGE_MONOGRAM,
                SLDF_PERSON_FORMALITY_FORMAL, "R");
  assert(sldf_person_name_record_exact(
             "ja", SLDF_PERSON_ORDER_SURNAME_FIRST, SLDF_PERSON_LENGTH_LONG,
             SLDF_PERSON_USAGE_REFERRING, SLDF_PERSON_FORMALITY_FORMAL) !=
         NULL);
  /* Converted CLDR de patterns. */
  format_expect("de", &f, SLDF_PERSON_ORDER_GIVEN_FIRST,
                SLDF_PERSON_LENGTH_LONG, SLDF_PERSON_USAGE_REFERRING,
                SLDF_PERSON_FORMALITY_FORMAL,
                "Dr. Robert James Smith Jr. MD");
  format_expect("de-DE", &f, SLDF_PERSON_ORDER_GIVEN_FIRST,
                SLDF_PERSON_LENGTH_MEDIUM, SLDF_PERSON_USAGE_REFERRING,
                SLDF_PERSON_FORMALITY_FORMAL, "Robert J. Smith Jr. MD");
  format_expect("de", &f, SLDF_PERSON_ORDER_GIVEN_FIRST,
                SLDF_PERSON_LENGTH_SHORT, SLDF_PERSON_USAGE_ADDRESSING,
                SLDF_PERSON_FORMALITY_FORMAL, "Dr. Smith");
  /* Converted CLDR fr patterns + -initial-retain hyphen preservation. */
  format_expect("fr", &f, SLDF_PERSON_ORDER_GIVEN_FIRST,
                SLDF_PERSON_LENGTH_LONG, SLDF_PERSON_USAGE_REFERRING,
                SLDF_PERSON_FORMALITY_FORMAL,
                "Dr. Robert James Smith Jr., MD");
  {
    sldf_person_name_fields_t hf;
    sucs_ex_char_t hg[32], hg2[32], hs[32];
    memset(&hf, 0, sizeof(hf));
    hf.given = ascii("Anne-Marie", hg, 32);
    hf.given2 = ascii("Jean-Luc", hg2, 32);
    hf.surname = ascii("Smith", hs, 32);
    format_expect("fr", &hf, SLDF_PERSON_ORDER_GIVEN_FIRST,
                  SLDF_PERSON_LENGTH_SHORT, SLDF_PERSON_USAGE_REFERRING,
                  SLDF_PERSON_FORMALITY_FORMAL, "A.-M. J.-L. Smith");
  }
  { /* grapheme-cluster initial: e + combining acute stays together */
    sldf_person_name_fields_t gf;
    sucs_ex_char_t gg[16], gs[16], gout[64];
    size_t gn = 0u;
    memset(&gf, 0, sizeof(gf));
    gg[0] = (sucs_ex_char_t)'e';
    gg[1] = (sucs_ex_char_t)0x0301u;
    gg[2] = (sucs_ex_char_t)'l';
    gg[3] = (sucs_ex_char_t)'i';
    gg[4] = (sucs_ex_char_t)'s';
    gg[5] = (sucs_ex_char_t)'e';
    gf.given.value = gg;
    gf.given.length = 6u;
    gf.surname = ascii("Smith", gs, 16);
    assert(sldf_person_name_format(
               "en", &gf, SLDF_PERSON_ORDER_GIVEN_FIRST,
               SLDF_PERSON_LENGTH_SHORT, SLDF_PERSON_USAGE_REFERRING,
               SLDF_PERSON_FORMALITY_FORMAL, gout, 64u, &gn) == SUTS_SLDF_OK);
    /* en short/formal: {given-initial}{given2-initial} {surname} */
    assert(gn == 9u);
    assert(gout[0] == (sucs_ex_char_t)'e' && gout[1] == (sucs_ex_char_t)0x0301u &&
           gout[2] == (sucs_ex_char_t)'.');
  }
  /* Converted CLDR ko patterns (surname-first). */
  format_expect("ko", &f, SLDF_PERSON_ORDER_SURNAME_FIRST,
                SLDF_PERSON_LENGTH_LONG, SLDF_PERSON_USAGE_REFERRING,
                SLDF_PERSON_FORMALITY_FORMAL, "Smith Robert James MD");
  format_expect("ko-KR", &f, SLDF_PERSON_ORDER_GIVEN_FIRST,
                SLDF_PERSON_LENGTH_LONG, SLDF_PERSON_USAGE_ADDRESSING,
                SLDF_PERSON_FORMALITY_FORMAL, "Smith Dr.");
  format_expect("ko", &f, SLDF_PERSON_ORDER_SURNAME_FIRST,
                SLDF_PERSON_LENGTH_LONG, SLDF_PERSON_USAGE_MONOGRAM,
                SLDF_PERSON_FORMALITY_FORMAL, "S");
  /* Converted CLDR es patterns (incl. surname2 monogram). */
  format_expect("es", &f, SLDF_PERSON_ORDER_GIVEN_FIRST,
                SLDF_PERSON_LENGTH_LONG, SLDF_PERSON_USAGE_ADDRESSING,
                SLDF_PERSON_FORMALITY_FORMAL, "Dr. Smith Jones");
  format_expect("es", &f, SLDF_PERSON_ORDER_GIVEN_FIRST,
                SLDF_PERSON_LENGTH_LONG, SLDF_PERSON_USAGE_MONOGRAM,
                SLDF_PERSON_FORMALITY_FORMAL, "RSJ");
  format_expect("es", &f, SLDF_PERSON_ORDER_GIVEN_FIRST,
                SLDF_PERSON_LENGTH_LONG, SLDF_PERSON_USAGE_REFERRING,
                SLDF_PERSON_FORMALITY_INFORMAL, "Bob Smith Jones");
  format_expect("root", &f, SLDF_PERSON_ORDER_GIVEN_FIRST,
                SLDF_PERSON_LENGTH_MEDIUM, SLDF_PERSON_USAGE_REFERRING,
                SLDF_PERSON_FORMALITY_FORMAL,
                "Dr. Robert James Smith Jones MD");
  format_expect("zz", &f, SLDF_PERSON_ORDER_GIVEN_FIRST,
                SLDF_PERSON_LENGTH_MEDIUM, SLDF_PERSON_USAGE_REFERRING,
                SLDF_PERSON_FORMALITY_FORMAL,
                "Dr. Robert James Smith Jones MD");
  reject("", SUTS_SLDF_ERR_BAD_TAG);
  reject("not a tag", SUTS_SLDF_ERR_BAD_TAG);
  reject("en--US", SUTS_SLDF_ERR_BAD_TAG);
  reject("1en", SUTS_SLDF_ERR_BAD_TAG);
  assert(sldf_person_name_format(
             NULL, &f, SLDF_PERSON_ORDER_GIVEN_FIRST, SLDF_PERSON_LENGTH_MEDIUM,
             SLDF_PERSON_USAGE_REFERRING, SLDF_PERSON_FORMALITY_FORMAL, out,
             64u, &n) == SUTS_SLDF_ERR_INVALID_ARG);
  assert(sldf_person_name_format("en", NULL, SLDF_PERSON_ORDER_GIVEN_FIRST,
                                 SLDF_PERSON_LENGTH_MEDIUM,
                                 SLDF_PERSON_USAGE_REFERRING,
                                 SLDF_PERSON_FORMALITY_FORMAL, out, 64u,
                                 &n) == SUTS_SLDF_ERR_INVALID_ARG);
  assert(sldf_person_name_format(
             "en", &f, SLDF_PERSON_ORDER_GIVEN_FIRST, SLDF_PERSON_LENGTH_MEDIUM,
             SLDF_PERSON_USAGE_REFERRING, SLDF_PERSON_FORMALITY_FORMAL, NULL,
             64u, &n) == SUTS_SLDF_ERR_INVALID_ARG);
  assert(sldf_person_name_format(
             "en", &f, SLDF_PERSON_ORDER_GIVEN_FIRST, SLDF_PERSON_LENGTH_MEDIUM,
             SLDF_PERSON_USAGE_REFERRING, SLDF_PERSON_FORMALITY_FORMAL, out,
             64u, NULL) == SUTS_SLDF_ERR_INVALID_ARG);
  assert(sldf_person_name_format(
             "en", &f, (sldf_person_name_order_t)99, SLDF_PERSON_LENGTH_MEDIUM,
             SLDF_PERSON_USAGE_REFERRING, SLDF_PERSON_FORMALITY_FORMAL, out,
             64u, &n) == SUTS_SLDF_ERR_INVALID_ARG);
  assert(sldf_person_name_format("en", &f, SLDF_PERSON_ORDER_GIVEN_FIRST,
                                 (sldf_person_name_length_t)99,
                                 SLDF_PERSON_USAGE_REFERRING,
                                 SLDF_PERSON_FORMALITY_FORMAL, out, 64u,
                                 &n) == SUTS_SLDF_ERR_INVALID_ARG);
  assert(sldf_person_name_format(
             "en", &f, SLDF_PERSON_ORDER_GIVEN_FIRST, SLDF_PERSON_LENGTH_MEDIUM,
             (sldf_person_name_usage_t)99, SLDF_PERSON_FORMALITY_FORMAL, out,
             64u, &n) == SUTS_SLDF_ERR_INVALID_ARG);
  assert(sldf_person_name_format(
             "en", &f, SLDF_PERSON_ORDER_GIVEN_FIRST, SLDF_PERSON_LENGTH_MEDIUM,
             SLDF_PERSON_USAGE_REFERRING, (sldf_person_name_formality_t)99, out,
             64u, &n) == SUTS_SLDF_ERR_INVALID_ARG);
  {
    sucs_ex_char_t short_out[2];
    short_out[0] = short_out[1] = (sucs_ex_char_t)'X';
    n = 99u;
    assert(sldf_person_name_format(
               "en", &f, SLDF_PERSON_ORDER_GIVEN_FIRST,
               SLDF_PERSON_LENGTH_SHORT, SLDF_PERSON_USAGE_ADDRESSING,
               SLDF_PERSON_FORMALITY_INFORMAL, short_out, 2u,
               &n) == SUTS_SLDF_ERR_OVERFLOW); /* output `Bob` needs 3 */
    assert(short_out[0] ==
           (sucs_ex_char_t)'X'); /* no truncated output on OVERFLOW */
    /* no truncated output on OVERFLOW */
  }
  {
    sucs_ex_char_t exact[4];
    size_t got = 0u;
    exact[0] = exact[1] = exact[2] = exact[3] = (sucs_ex_char_t)'X';
    assert(sldf_person_name_format(
               "en", &f, SLDF_PERSON_ORDER_GIVEN_FIRST,
               SLDF_PERSON_LENGTH_SHORT, SLDF_PERSON_USAGE_ADDRESSING,
               SLDF_PERSON_FORMALITY_INFORMAL, exact, 3u,
               &got) == SUTS_SLDF_OK); /* cap=3 has no NUL reservation */
    assert(got == 3u && exact[0] == (sucs_ex_char_t)'B' &&
           exact[1] == (sucs_ex_char_t)'o' && exact[2] == (sucs_ex_char_t)'b' &&
           exact[3] == (sucs_ex_char_t)'X');
  }
  printf("All SUTS-003 Phase 8 PersonNames tests passed.\n");
  return 0;
}
