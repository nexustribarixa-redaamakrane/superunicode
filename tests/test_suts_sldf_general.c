/* Host unit tests for SUTS-003 (SLDF) Phase 2 — General locale data.
 *
 * Exercises the compiled General registry in src/suts/suts_sldf_general.c
 * against the XML datasets in data/sldf/general/ and the public interface in
 * include/suts/suts_sldf_general.h.
 */

#include <stdio.h>
#include <assert.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#include "suts/suts_sldf_general.h"

static void test_versions(void)
{
    assert(sldf_general_version_string() != NULL);
    assert(strcmp(sldf_general_version_string(), "1.0.0") == 0);
    assert(strcmp(sldf_general_data_version(), "1.0") == 0);
    assert(strcmp(sldf_general_schema_version(), "1.0") == 0);
    printf("[PASS] test_versions\n");
}

static void test_registry(void)
{
    const sldf_general_record_t* r;
    size_t n = sldf_general_registry_count();

    assert(n == 15u); /* root + 14 locales incl. sr/pt/ko/nl/uk/sv */
    assert(sldf_general_record_at(n) == NULL);

    r = sldf_general_record("en");
    assert(r != NULL);
    assert(strcmp(r->tag, "en") == 0);
    assert(sldf_general_record("EN-us") != NULL);
    assert(sldf_general_record("iw") != NULL); /* legacy alias -> he */
    assert(strcmp(sldf_general_record("iw")->tag, "he") == 0);
    assert(sldf_general_record("de-AT") == NULL); /* not a compiled Core tag */
    assert(sldf_general_record("not a tag") == NULL);
    assert(sldf_general_record(NULL) == NULL);
    printf("[PASS] test_registry\n");
}

static void test_display_names(void)
{
    const sldf_general_name_t* e;

    assert(strcmp(sldf_general_display_name(
                      "en", SUTS_SLDF_GENERAL_NAME_LANGUAGE, "de"),
                  "German") == 0);
    assert(strcmp(sldf_general_display_name(
                      "en-US", SUTS_SLDF_GENERAL_NAME_LANGUAGE, "de"),
                  "German") == 0);
    assert(strcmp(sldf_general_display_name(
                      "de", SUTS_SLDF_GENERAL_NAME_LANGUAGE, "en"),
                  "Englisch") == 0);
    assert(strcmp(sldf_general_display_name(
                      "fr", SUTS_SLDF_GENERAL_NAME_TERRITORY, "DE"),
                  "Allemagne") == 0);
    assert(strcmp(sldf_general_display_name(
                      "en", SUTS_SLDF_GENERAL_NAME_TERRITORY, "US"),
                  "United States") == 0);
    assert(strcmp(sldf_general_display_name(
                      "en", SUTS_SLDF_GENERAL_NAME_VARIANT, "1901"),
                  "Traditional German orthography") == 0);
    assert(strcmp(sldf_general_display_name(
                      "de", SUTS_SLDF_GENERAL_NAME_VARIANT, "1901"),
                  "Alte deutsche Rechtschreibung") == 0);

    e = sldf_general_name_entry("en", SUTS_SLDF_GENERAL_NAME_LANGUAGE, "fr");
    assert(e != NULL && strcmp(e->code, "fr") == 0);
    assert(strcmp(e->name, "French") == 0);

    assert(sldf_general_display_name(
               "en", SUTS_SLDF_GENERAL_NAME_LANGUAGE, "zz") == NULL);
    assert(sldf_general_display_name(
               "en", (sldf_general_name_kind_t)99, "de") == NULL);
    assert(sldf_general_name_entry(NULL, SUTS_SLDF_GENERAL_NAME_LANGUAGE,
                                   "de") == NULL);
    assert(sldf_general_name_entry("en", SUTS_SLDF_GENERAL_NAME_LANGUAGE,
                                   NULL) == NULL);
    printf("[PASS] test_display_names\n");
}

static void test_format_locale(void)
{
    char buf[128];

    assert(sldf_general_format_locale("en", "de-DE", buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(strcmp(buf, "German (Germany)") == 0);

    assert(sldf_general_format_locale("en", "de-AT", buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(strcmp(buf, "German (Austria)") == 0);

    assert(sldf_general_format_locale("de", "en-US", buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(strcmp(buf, "Englisch (Vereinigte Staaten)") == 0);

    assert(sldf_general_format_locale("en", "ja", buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(strcmp(buf, "Japanese") == 0);

    assert(sldf_general_format_locale("en", "zh-Hans-CN", buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(strcmp(buf, "Chinese (Simplified Han, China)") == 0);
    assert(sldf_general_format_locale("en", "sr-Latn-RS", buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(strcmp(buf, "Serbian (Latin, Serbia)") == 0);
    assert(sldf_general_format_locale("en", "sr-Cyrl-RS", buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(strcmp(buf, "Serbian (Cyrillic, Serbia)") == 0);
    assert(sldf_general_format_locale("sr", "sr-Latn-RS", buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(strcmp(buf, "српски (latinica, Србија)") == 0);
    assert(sldf_general_format_locale("pt", "pt-BR", buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(strcmp(buf, "português (Brasil)") == 0);
    assert(sldf_general_format_locale("pt", "pt-PT", buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(strcmp(buf, "português (Portugal)") == 0);
    assert(sldf_general_format_locale("ko", "ko-KR", buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(strcmp(buf, "한국어 (대한민국)") == 0);
    assert(sldf_general_format_locale("ko", "ko-Hang-KR", buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(strcmp(buf, "한국어 (한글, 대한민국)") == 0);
    assert(sldf_general_format_locale("nl", "nl-NL", buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(strcmp(buf, "Nederlands (Nederland)") == 0);
    assert(sldf_general_format_locale("uk", "uk-UA", buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(strcmp(buf, "українська (Україна)") == 0);
    assert(sldf_general_format_locale("sv", "sv-SE", buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(strcmp(buf, "svenska (Sverige)") == 0);

    assert(sldf_general_format_locale("fr", "de-DE", buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(strcmp(buf, "allemand (Allemagne)") == 0);

    assert(sldf_general_format_locale("en", "iw", buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(strcmp(buf, "Hebrew") == 0);

    assert(sldf_general_format_locale("de", "de-DE-1901", buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(strcmp(buf, "Deutsch (Deutschland) (Alte deutsche Rechtschreibung)")
           == 0);
    assert(sldf_general_format_locale("en", "de-DE-1901-posix", buf,
                                      sizeof(buf)) == SUTS_SLDF_OK);
    assert(strcmp(buf, "German (Germany) (Traditional German orthography) "
                       "(POSIX)") == 0);

    assert(sldf_general_format_locale("en", "de-DE", buf, 4u) ==
           SUTS_SLDF_ERR_OVERFLOW);
    assert(sldf_general_format_locale(NULL, "de-DE", buf, sizeof(buf)) ==
           SUTS_SLDF_ERR_INVALID_ARG);
    assert(sldf_general_format_locale("en", "en_US", buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(sldf_general_format_locale("zz", "de-DE", buf, sizeof(buf)) ==
           SUTS_SLDF_NOT_FOUND);
    printf("[PASS] test_format_locale\n");
}

static void test_layout_measurement_context(void)
{
    assert(sldf_general_text_direction("en") == SUTS_SLDF_GENERAL_TEXT_LTR);
    assert(sldf_general_text_direction("ar") == SUTS_SLDF_GENERAL_TEXT_RTL);
    assert(sldf_general_text_direction("he-IL") == SUTS_SLDF_GENERAL_TEXT_RTL);
    assert(sldf_general_text_direction("xx") == SUTS_SLDF_GENERAL_TEXT_LTR);

    assert(sldf_general_line_orientation("en") ==
           SUTS_SLDF_GENERAL_ORIENT_HORIZONTAL);

    assert(sldf_general_measurement_system("en") ==
           SUTS_SLDF_GENERAL_MEASUREMENT_US);
    assert(sldf_general_measurement_system("en-US") ==
           SUTS_SLDF_GENERAL_MEASUREMENT_US);
    assert(sldf_general_measurement_system("de") ==
           SUTS_SLDF_GENERAL_MEASUREMENT_METRIC);
    assert(sldf_general_measurement_system("xx") ==
           SUTS_SLDF_GENERAL_MEASUREMENT_METRIC);

    assert(sldf_general_context_transform(
               "en", SUTS_SLDF_GENERAL_CONTEXT_UI_LIST_OR_MENU) ==
           SUTS_SLDF_GENERAL_TRANSFORM_TITLECASE);
    assert(sldf_general_context_transform(
               "en", SUTS_SLDF_GENERAL_CONTEXT_STAND_ALONE) ==
           SUTS_SLDF_GENERAL_TRANSFORM_UPPERCASE);
    assert(sldf_general_context_transform(
               "de", SUTS_SLDF_GENERAL_CONTEXT_STAND_ALONE) ==
           SUTS_SLDF_GENERAL_TRANSFORM_NONE);
    assert(sldf_general_context_transform(
               "en", (sldf_general_context_t)99) ==
           SUTS_SLDF_GENERAL_TRANSFORM_NONE);
    {
        char buf[64];
        assert(sldf_general_apply_context_transform(
                   "en", SUTS_SLDF_GENERAL_CONTEXT_UI_LIST_OR_MENU,
                   "hELLO wORLD", buf, sizeof(buf)) == SUTS_SLDF_OK);
        assert(strcmp(buf, "Hello World") == 0);
        assert(sldf_general_apply_context_transform(
                   "en", SUTS_SLDF_GENERAL_CONTEXT_STAND_ALONE, "mixed Case",
                   buf, sizeof(buf)) == SUTS_SLDF_OK);
        assert(strcmp(buf, "MIXED CASE") == 0);
        /* NONE transform copies unchanged */
        assert(sldf_general_apply_context_transform(
                   "de", SUTS_SLDF_GENERAL_CONTEXT_STAND_ALONE, "mixed Case",
                   buf, sizeof(buf)) == SUTS_SLDF_OK);
        assert(strcmp(buf, "mixed Case") == 0);
        buf[0] = 'X';
        assert(sldf_general_apply_context_transform(
                   "en", SUTS_SLDF_GENERAL_CONTEXT_UI_LIST_OR_MENU, "hello",
                   buf, 3u) == SUTS_SLDF_ERR_OVERFLOW);
        assert(buf[0] == 'X');
        assert(sldf_general_apply_context_transform(
                   NULL, SUTS_SLDF_GENERAL_CONTEXT_UI_LIST_OR_MENU, "x", buf,
                   sizeof(buf)) == SUTS_SLDF_ERR_INVALID_ARG);
        assert(sldf_general_apply_context_transform(
                   "not a tag", SUTS_SLDF_GENERAL_CONTEXT_UI_LIST_OR_MENU,
                   "x", buf, sizeof(buf)) == SUTS_SLDF_ERR_BAD_TAG);
        assert(sldf_general_apply_context_transform(
                   "en", (sldf_general_context_t)99, "x", buf,
                   sizeof(buf)) == SUTS_SLDF_ERR_INVALID_ARG);
    }
    printf("[PASS] test_layout_measurement_context\n");
}

static void test_exemplars(void)
{
    const sldf_general_exemplar_t* ex;

    ex = sldf_general_exemplar("en", SUTS_SLDF_GENERAL_EXEMPLAR_MAIN);
    assert(ex != NULL);
    assert(ex->type == SUTS_SLDF_GENERAL_EXEMPLAR_MAIN);
    assert(ex->count > 0u);

    assert(sldf_general_exemplar_contains(
               "en", SUTS_SLDF_GENERAL_EXEMPLAR_MAIN, (sucs_ex_char_t)'a'));
    assert(!sldf_general_exemplar_contains(
               "en", SUTS_SLDF_GENERAL_EXEMPLAR_MAIN, (sucs_ex_char_t)0x00E4));
    assert(sldf_general_exemplar_contains(
               "de", SUTS_SLDF_GENERAL_EXEMPLAR_MAIN, (sucs_ex_char_t)0x00E4));
    assert(sldf_general_exemplar_contains(
               "en-US", SUTS_SLDF_GENERAL_EXEMPLAR_AUXILIARY,
               (sucs_ex_char_t)0x00E9));
    assert(sldf_general_exemplar_contains(
               "ar", SUTS_SLDF_GENERAL_EXEMPLAR_NUMBERS,
               (sucs_ex_char_t)0x0661));

    assert(sldf_general_exemplar("en", SUTS_SLDF_GENERAL_EXEMPLAR_INDEX) ==
           NULL);
    assert(sldf_general_exemplar("en",
                                 (sldf_general_exemplar_type_t)99) == NULL);
    assert(!sldf_general_exemplar_contains(
               "en", SUTS_SLDF_GENERAL_EXEMPLAR_INDEX,
               (sucs_ex_char_t)'a'));
    printf("[PASS] test_exemplars\n");
}

static void test_delimiters_and_lists(void)
{
    const sldf_general_delimiters_t* d;
    const sldf_general_list_patterns_t* p;
    char buf[128];
    const char* items2[] = { "a", "b" };
    const char* items3[] = { "a", "b", "c" };

    d = sldf_general_delimiters("fr");
    assert(d != NULL);
    assert(strcmp(d->start, "\xC2\xAB\xE2\x80\xAF") == 0);
    assert(strcmp(d->end, "\xE2\x80\xAF\xC2\xBB") == 0);
    assert(strcmp(d->list_separator, ";") == 0);
    assert(sldf_general_delimiters("en-US") != NULL);

    p = sldf_general_list_patterns("de");
    assert(p != NULL);
    assert(strcmp(p->end, "{0} und {1}") == 0);
    assert(sldf_general_list_patterns("en-US") != NULL);

    assert(sldf_general_list_join("en", items2, 2u, buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(strcmp(buf, "a, and b") == 0);

    assert(sldf_general_list_join("en", items3, 3u, buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(strcmp(buf, "a, b, and c") == 0);

    assert(sldf_general_list_join("de", items3, 3u, buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(strcmp(buf, "a, b und c") == 0);

    assert(sldf_general_list_join("fr", items2, 2u, buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(strcmp(buf, "a et b") == 0);

    assert(sldf_general_list_join("ja", items2, 2u, buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(strcmp(buf, "a\xE3\x80\x81" "b") == 0);

    assert(sldf_general_list_join("ar", items3, 3u, buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(strcmp(buf, "a\xD8\x8C b\xD8\x8C \xD9\x88" "c") == 0);

    assert(sldf_general_list_join("en", items3, 1u, buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(strcmp(buf, "a") == 0);

    assert(sldf_general_list_join("en", items2, 0u, buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(strcmp(buf, "") == 0);

    assert(sldf_general_list_join("en", items2, 2u, buf, 2u) ==
           SUTS_SLDF_ERR_OVERFLOW);
    assert(sldf_general_list_join(NULL, items2, 2u, buf, sizeof(buf)) ==
           SUTS_SLDF_ERR_INVALID_ARG);
    assert(sldf_general_list_join("en", NULL, 2u, buf, sizeof(buf)) ==
           SUTS_SLDF_ERR_INVALID_ARG);
    printf("[PASS] test_delimiters_and_lists\n");
}

static void test_units_and_annotations(void)
{
    const sldf_general_unit_t* u;

    u = sldf_general_unit("en", "celsius");
    assert(u != NULL);
    assert(strcmp(u->display_name, "degrees Celsius") == 0);
    assert(strcmp(u->pattern, "{0}\xC2\xB0" "C") == 0);

    u = sldf_general_unit("en-US", "kilogram");
    assert(u != NULL);
    assert(strcmp(u->display_name, "kilograms") == 0);

    u = sldf_general_unit("de", "meter");
    assert(u != NULL);
    assert(strcmp(u->display_name, "Meter") == 0);

    assert(sldf_general_unit("en", "stone") == NULL);
    assert(sldf_general_unit("en", NULL) == NULL);

    assert(strcmp(sldf_general_unit_preference("en", "length"), "meter") == 0);
    assert(strcmp(sldf_general_unit_preference("de", "length"), "meter") == 0);
    assert(sldf_general_unit_preference("ja", "length") == NULL);
    assert(sldf_general_unit_preference("en", "zzz") == NULL);

    assert(strcmp(sldf_general_annotation("en", (sucs_ex_char_t)0x0041),
                  "Latin capital A") == 0);
    assert(strcmp(sldf_general_annotation("en-US", (sucs_ex_char_t)0x00E9),
                  "Latin small E with acute") == 0);
    assert(sldf_general_annotation("de", (sucs_ex_char_t)0x0041) == NULL);
    assert(sldf_general_annotation("en", (sucs_ex_char_t)0x005A) == NULL);
    printf("[PASS] test_units_and_annotations\n");
}

static void test_validation(void)
{
    sldf_general_validation_t v;

    memset(&v, 0, sizeof(v));
    assert(sldf_general_registry_validate(&v) == SUTS_SLDF_OK);
    assert(v.code == SUTS_SLDF_GENERAL_VALID_OK);
    printf("[PASS] test_validation\n");
}

static void test_segmentation(void)
{
    sucs_ex_char_t grapheme[3] = {(sucs_ex_char_t)'a', (sucs_ex_char_t)0x0301u,
                                  (sucs_ex_char_t)'b'};
    sucs_ex_char_t words[11];
    sucs_ex_char_t sentence[7] = {(sucs_ex_char_t)'H', (sucs_ex_char_t)'i',
                                  (sucs_ex_char_t)'.', (sucs_ex_char_t)' ',
                                  (sucs_ex_char_t)'B', (sucs_ex_char_t)'y',
                                  (sucs_ex_char_t)'e'};
    size_t offs[16];
    size_t count = 99u;
    size_t i;
    const char* w = "hello world";
    for (i = 0u; i < 11u; i++)
        words[i] = (sucs_ex_char_t)(unsigned char)w[i];
    /* grapheme: a + combining acute is one cluster, then b; len sentinel. */
    assert(sldf_general_segment_boundaries("en", SUTS_SLDF_SEG_GRAPHEME,
                                           grapheme, 3u, offs, 16u,
                                           &count) == SUTS_SLDF_OK);
    assert(count == 2u && offs[0] == 2u && offs[1] == 3u);
    /* word: boundaries at the space and at 'w', plus end sentinel. */
    assert(sldf_general_segment_boundaries("en", SUTS_SLDF_SEG_WORD, words,
                                           11u, offs, 16u, &count) == SUTS_SLDF_OK);
    assert(count == 3u && offs[0] == 5u && offs[1] == 6u && offs[2] == 11u);
    /* sentence: at least one internal boundary, always end sentinel. */
    assert(sldf_general_segment_boundaries("en", SUTS_SLDF_SEG_SENTENCE,
                                           sentence, 7u, offs, 16u,
                                           &count) == SUTS_SLDF_OK);
    assert(count >= 2u && offs[count - 1u] == 7u);
    for (i = 1u; i < count; i++)
        assert(offs[i] > offs[i - 1u]);
    /* empty text */
    count = 99u;
    assert(sldf_general_segment_boundaries("en", SUTS_SLDF_SEG_WORD, words, 0u,
                                           offs, 16u, &count) == SUTS_SLDF_OK);
    assert(count == 0u);
    /* errors leave count unchanged */
    count = 123u;
    offs[0] = 77u;
    assert(sldf_general_segment_boundaries("en", SUTS_SLDF_SEG_WORD, words,
                                           11u, offs, 2u, &count) ==
           SUTS_SLDF_ERR_OVERFLOW);
    assert(count == 123u);
    assert(sldf_general_segment_boundaries(NULL, SUTS_SLDF_SEG_WORD, words,
                                           11u, offs, 16u, &count) ==
           SUTS_SLDF_ERR_INVALID_ARG);
    assert(sldf_general_segment_boundaries("en", (sldf_general_segment_level_t)9,
                                           words, 11u, offs, 16u, &count) ==
           SUTS_SLDF_ERR_INVALID_ARG);
    assert(sldf_general_segment_boundaries("not a tag", SUTS_SLDF_SEG_WORD,
                                           words, 11u, offs, 16u, &count) ==
           SUTS_SLDF_ERR_BAD_TAG);
    assert(sldf_general_segment_boundaries("en", SUTS_SLDF_SEG_WORD, NULL, 1u,
                                           offs, 16u, &count) ==
           SUTS_SLDF_ERR_INVALID_ARG);
    assert(sldf_general_segment_boundaries("en", SUTS_SLDF_SEG_WORD, words,
                                           11u, NULL, 16u, &count) ==
           SUTS_SLDF_ERR_INVALID_ARG);
    printf("[PASS] test_segmentation\n");
}

int main(void)
{
    test_versions();
    test_registry();
    test_display_names();
    test_format_locale();
    test_layout_measurement_context();
    test_exemplars();
    test_delimiters_and_lists();
    test_units_and_annotations();
    test_segmentation();
    test_validation();
    printf("All SUTS-003 Phase 2 General tests passed.\n");
    return 0;
}
