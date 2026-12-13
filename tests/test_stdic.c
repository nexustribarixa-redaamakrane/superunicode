/* SUStdIClib (SuperUnicode 0.1.0) — integration tests.
 *
 * Exercises every public module against the real engines underneath
 * (SLDF, SUCA, SRE, SUCF, STS, SBR, SDF, vSUTF). Natural languages
 * only: conlang support is SuperUnicode 0.2.0 (docs/stdic/ROADMAP.md)
 * and no conlang behaviour is tested or claimed here. */

#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "stdic/stdic.h"

/* ── helpers ──────────────────────────────────────────────────────── */

static void ascii_cps(const char* s, sucs_ex_char_t* out, size_t* n)
{
    size_t i = 0;
    while (s[i]) { out[i] = (sucs_ex_char_t)(unsigned char)s[i]; i++; }
    *n = i;
}

static bool cps_ascii_eq(const sucs_ex_char_t* s, size_t n, const char* want)
{
    size_t i = 0;
    while (want[i] && i < n) {
        if (s[i] != (sucs_ex_char_t)(unsigned char)want[i]) return false;
        i++;
    }
    return i == n && want[i] == '\0';
}

static bool cps_eq(const sucs_ex_char_t* a, const sucs_ex_char_t* b, size_t n)
{
    size_t i;
    for (i = 0; i < n; i++) if (a[i] != b[i]) return false;
    return true;
}

/* ── identity ─────────────────────────────────────────────────────── */

static void test_identity(void)
{
    assert(strcmp(stdic_version_string(), "0.1.0") == 0);
    assert(strstr(stdic_superunicode_version_string(), "0.1.0") != NULL);
    assert(strcmp(stdic_status_name(STDIC_OK), "STDIC_OK") == 0);
    assert(strcmp(stdic_status_name(STDIC_ERR_PARSE), "STDIC_ERR_PARSE") == 0);
    assert(strcmp(stdic_status_name((stdic_status_t)999),
                  "STDIC_ERR_UNKNOWN") == 0);
    assert(stdic_locale_is_turkic("tr-TR"));
    assert(stdic_locale_is_turkic("AZ"));
    assert(!stdic_locale_is_turkic("en-US"));
    assert(!stdic_locale_is_turkic("root"));
    assert(!stdic_locale_is_turkic(NULL));
    printf("[PASS] test_identity\n");
}

/* ── char ─────────────────────────────────────────────────────────── */

static void test_char(void)
{
    unsigned v = 99u;
    sucs_ex_char_t arab_digits[10];
    int i;

    assert(stdic_char_is_letter(0x41));
    assert(stdic_char_is_letter(0x3B1));      /* Greek alpha */
    assert(!stdic_char_is_letter(0x35));      /* '5' */
    assert(stdic_char_is_number(0x35));
    assert(stdic_char_is_mark(0x301));
    assert(stdic_char_is_whitespace(0x20));
    assert(stdic_char_is_whitespace(0xA0));
    assert(stdic_char_is_whitespace(0x202F));
    assert(stdic_char_is_uppercase(0xC9));    /* É */
    assert(stdic_char_is_lowercase(0xE9));    /* é */
    assert(stdic_char_is_titlecase(0x01C8));  /* ǈ */
    assert(stdic_char_is_alphanumeric(0x35));
    assert(stdic_char_is_ascii(0x7F));
    assert(!stdic_char_is_ascii(0x80));
    assert(stdic_char_is_control(0x01));
    assert(stdic_char_is_control(0x85));
    assert(!stdic_char_is_control(0x41));
    assert(stdic_char_is_printable(0x41));
    assert(!stdic_char_is_printable(0x01));
    assert(!stdic_char_is_printable(0x00110000ULL)); /* SCP */
    assert(stdic_char_ccc(0x301) == 230);
    assert(stdic_char_ccc(0x41) == 0);

    assert(stdic_char_is_digit(0x35));
    assert(stdic_char_digit_value(0x665, &v) && v == 5u); /* ٥ */
    assert(stdic_char_digit_value(0xFF15, &v) && v == 5u);
    assert(!stdic_char_digit_value(0x41, &v));
    for (i = 0; i < 10; i++) arab_digits[i] = (sucs_ex_char_t)(0x660 + i);
    assert(stdic_char_digit_value_in_system(0x666, arab_digits) == 6);
    assert(stdic_char_digit_value_in_system(0x35, arab_digits) == -1);

    /* Simple case mapping. */
    assert(stdic_char_to_upper(0x61, NULL) == 0x41);
    assert(stdic_char_to_lower(0x41, NULL) == 0x61);
    assert(stdic_char_to_upper(0xE9, NULL) == 0xC9);   /* é -> É */
    assert(stdic_char_to_lower(0xC9, NULL) == 0xE9);
    assert(stdic_char_to_lower(0x178, NULL) == 0xFF);  /* Ÿ -> ÿ */
    assert(stdic_char_to_upper(0x17F, NULL) == 0x53);  /* ſ -> S */
    assert(stdic_char_to_upper(0x3B1, NULL) == 0x391); /* α -> Α */
    assert(stdic_char_to_lower(0x391, NULL) == 0x3B1);
    assert(stdic_char_to_upper(0x3C2, NULL) == 0x3A3); /* ς -> Σ */
    assert(stdic_char_to_upper(0x561, NULL) == 0x531); /* Armenian */
    assert(stdic_char_to_lower(0x531, NULL) == 0x561);
    assert(stdic_char_to_upper(0x430, NULL) == 0x410); /* Cyrillic */
    /* Multi-codepoint full mappings stay unchanged (simple mapping). */
    assert(stdic_char_to_upper(0xDF, NULL) == 0xDF);   /* ß */
    assert(stdic_char_to_lower(0x130, NULL) == 0x130); /* İ default */
    /* Turkic tailoring. */
    assert(stdic_char_to_lower(0x49, "tr-TR") == 0x131); /* I -> ı */
    assert(stdic_char_to_upper(0x69, "tr") == 0x130);    /* i -> İ */
    assert(stdic_char_to_lower(0x130, "az") == 0x69);    /* İ -> i */
    assert(stdic_char_to_lower(0x49, "en") == 0x69);     /* default */
    assert(stdic_char_to_fold(0x3C2, NULL) == 0x3C3);    /* ς folds σ */
    assert(stdic_char_equal_folded(0xC9, 0xE9, NULL));
    assert(!stdic_char_equal_folded(0x41, 0x42, NULL));
    /* Full case folding: multi-codepoint mappings. */
    {
        sucs_ex_char_t out[8];
        size_t n;
        /* ß -> SS */
        n = stdic_char_to_upper_full(0xDF, NULL, out, 8);
        assert(n == 2u && out[0] == 0x53 && out[1] == 0x53);
        /* İ -> i + combining dot above (default locale) */
        n = stdic_char_to_lower_full(0x130, NULL, out, 8);
        assert(n == 2u && out[0] == 0x69 && out[1] == 0x307);
        /* İ -> i (Turkic locale, 1:1 via simple table) */
        n = stdic_char_to_lower_full(0x130, "tr", out, 8);
        assert(n == 1u && out[0] == 0x69);
        /* ı -> I + combining dot above (Turkic locale, full mapping) */
        n = stdic_char_to_upper_full(0x131, "tr", out, 8);
        assert(n == 2u && out[0] == 0x49 && out[1] == 0x307);
        /* Measurement mode: out NULL returns required count */
        n = stdic_char_to_upper_full(0xDF, NULL, NULL, 0);
        assert(n == 2u);
        /* Identity when no mapping */
        n = stdic_char_to_upper_full(0x41, NULL, out, 8);
        assert(n == 1u && out[0] == 0x41);
    }
    printf("[PASS] test_char\n");
}

/* ── string ───────────────────────────────────────────────────────── */

static void test_string(void)
{
    sucs_ex_char_t a[32], b[32], out[32];
    size_t an, bn, on, idx;

    ascii_cps("hello world", a, &an);
    ascii_cps("hello world", b, &bn);
    assert(stdic_string_equal(a, an, b, bn));
    assert(stdic_string_compare(a, an, b, bn) == 0);
    ascii_cps("hellp", b, &bn);
    assert(stdic_string_compare(a, an, b, bn) < 0);
    assert(stdic_string_compare_folded(NULL, a, an, a, an) == 0);

    ascii_cps("WORLD", b, &bn);
    ascii_cps("hello world", a, &an);
    assert(stdic_string_compare_folded("en", a, an,
                 (const sucs_ex_char_t[]){'h','e','l','l','o',' ','W','O','R','L','D'}, 11) == 0);
    (void)b;

    assert(stdic_string_find(a, an, (const sucs_ex_char_t[]){'w','o','r','l','d'}, 5, 0, &idx) == STDIC_OK && idx == 6u);
    assert(stdic_string_find(a, an, (const sucs_ex_char_t[]){'z','z'}, 2, 0, &idx) == STDIC_NOT_FOUND);
    assert(stdic_string_find(a, an, NULL, 0, 3, &idx) == STDIC_OK && idx == 3u);
    assert(stdic_string_find(a, an, (const sucs_ex_char_t[]){'h'}, 1, 0, NULL) == STDIC_ERR_INVALID_ARG);
    ascii_cps("WORLD", b, &bn);
    assert(stdic_string_find_folded("en", a, an, b, bn, 0, &idx) == STDIC_OK && idx == 6u);
    assert(stdic_string_contains(a, an, b, 0));
    assert(stdic_string_starts_with(a, an, (const sucs_ex_char_t[]){'h','e'}, 2));
    assert(stdic_string_ends_with(a, an, (const sucs_ex_char_t[]){'l','d'}, 2));
    assert(!stdic_string_ends_with(a, an, (const sucs_ex_char_t[]){'x'}, 1));

    /* Case transforms. */
    {
        const sucs_ex_char_t in[] = {0x68, 0xE9, 0x6C, 0x6C, 0x6F}; /* héllo */
        const sucs_ex_char_t up[] = {0x48, 0xC9, 0x4C, 0x4C, 0x4F};
        assert(stdic_string_to_upper("en", in, 5, out, 32, &on) == STDIC_OK);
        assert(on == 5u && cps_eq(out, up, 5));
        assert(stdic_string_to_lower("en", up, 5, out, 32, &on) == STDIC_OK);
        assert(cps_eq(out, in, 5));
        assert(stdic_string_to_upper("en", in, 5, out, 4, &on) == STDIC_ERR_BUFFER_TOO_SMALL);
        assert(stdic_string_to_upper("en", in, 5, (sucs_ex_char_t*)in, 5, &on) == STDIC_ERR_INVALID_ARG);
    }
    /* Greek final sigma. */
    {
        const sucs_ex_char_t w1[] = {0x391, 0x03A3};       /* ΑΣ */
        const sucs_ex_char_t e1[] = {0x3B1, 0x3C2};       /* ας */
        const sucs_ex_char_t w2[] = {0x03A3, 0x391};       /* Σα */
        const sucs_ex_char_t e2[] = {0x3C3, 0x3B1};       /* σα */
        assert(stdic_string_to_lower("el", w1, 2, out, 32, &on) == STDIC_OK && cps_eq(out, e1, 2));
        assert(stdic_string_to_lower("el", w2, 2, out, 32, &on) == STDIC_OK && cps_eq(out, e2, 2));
    }
    /* In-place Turkic. */
    {
        sucs_ex_char_t s[] = {(sucs_ex_char_t)'I', (sucs_ex_char_t)'i'};
        assert(stdic_string_lower_in_place("tr", s, 2) == STDIC_OK);
        assert(s[0] == 0x131 && s[1] == 0x69);
        assert(stdic_string_upper_in_place("tr", s, 2) == STDIC_OK);
        assert(s[0] == 0x49 && s[1] == 0x130);
    }
    /* Trim / reverse / count. */
    {
        ascii_cps("  ab  ", a, &an);
        assert(stdic_string_trim(a, an, out, 32, &on) == STDIC_OK);
        assert(on == 2u && cps_ascii_eq(out, on, "ab"));
    }
    ascii_cps("abc", a, &an);
    assert(stdic_string_reverse(a, an, out, 32, &on) == STDIC_OK);
    assert(cps_ascii_eq(out, on, "cba"));
    assert(stdic_string_reverse(out, on, out, 32, &on) == STDIC_OK);
    assert(cps_ascii_eq(out, on, "abc"));
    {
        const sucs_ex_char_t mixed[] = {'a', '1', 0xE9, '2'};
        assert(stdic_string_count_letters(mixed, 4) == 2u);
        assert(stdic_string_count_digits(mixed, 4) == 2u);
    }
    printf("[PASS] test_string\n");
}

/* ── locale ───────────────────────────────────────────────────────── */

static void test_locale(void)
{
    char buf[STDIC_LOCALE_MAX_TAG];
    char chain[8][STDIC_LOCALE_MAX_TAG];
    size_t count = 0u;
    stdic_locale_id_t id;

    assert(stdic_locale_id_valid("en-US"));
    assert(stdic_locale_id_valid("root"));
    assert(!stdic_locale_id_valid("en--US"));
    assert(!stdic_locale_id_valid(""));
    assert(!stdic_locale_id_valid(NULL));

    assert(stdic_locale_canonicalize("EN_us", buf, sizeof(buf)) == STDIC_OK);
    assert(strcmp(buf, "en-US") == 0);
    assert(stdic_locale_canonicalize("IW-il", buf, sizeof(buf)) == STDIC_OK);
    assert(strcmp(buf, "he-IL") == 0);
    assert(stdic_locale_canonicalize("en--US", buf, sizeof(buf)) == STDIC_ERR_BAD_TAG);

    assert(stdic_locale_parse("de-DE", &id) == STDIC_OK);
    assert(strcmp(id.language, "de") == 0);
    assert(strcmp(id.territory, "DE") == 0);
    assert(id.is_root == 0);
    assert(stdic_locale_parse("root", &id) == STDIC_OK && id.is_root == 1);
    assert(stdic_locale_format_id(&id, buf, sizeof(buf)) == STDIC_OK);
    assert(strcmp(buf, "root") == 0);

    assert(stdic_locale_count() > 0u);
    assert(stdic_locale_tag_at(0, buf, sizeof(buf)));
    assert(!stdic_locale_tag_at(stdic_locale_count(), buf, sizeof(buf)));
    assert(stdic_locale_is_available("en"));
    assert(stdic_locale_is_available("en-US"));
    assert(!stdic_locale_is_available("xx-YY"));
    assert(stdic_locale_best_match("de-AT", buf, sizeof(buf)));
    assert(strcmp(buf, "de") == 0);

    assert(stdic_locale_parent("zh-Hans-CN", buf, sizeof(buf)) == STDIC_OK);
    assert(strcmp(buf, "zh-Hans") == 0);
    assert(stdic_locale_parent("zh-Hans", buf, sizeof(buf)) == STDIC_OK);
    assert(strcmp(buf, "zh") == 0);
    assert(stdic_locale_parent("zh", buf, sizeof(buf)) == STDIC_OK);
    assert(strcmp(buf, "root") == 0);
    assert(stdic_locale_parent("root", buf, sizeof(buf)) == STDIC_NOT_FOUND);

    assert(stdic_locale_fallback_chain("en-US", chain, 8, &count) == STDIC_OK);
    assert(count == 3u);
    assert(strcmp(chain[0], "en-US") == 0);
    assert(strcmp(chain[1], "en") == 0);
    assert(strcmp(chain[2], "root") == 0);
    assert(stdic_locale_is_ancestor("en", "en-US"));
    assert(stdic_locale_is_ancestor("root", "de-DE"));
    assert(!stdic_locale_is_ancestor("de", "en-US"));

    assert(stdic_locale_maximize("en", buf, sizeof(buf)) == STDIC_OK);
    assert(strcmp(buf, "en-Latn-US") == 0);
    assert(stdic_locale_maximize("zh-Hant", buf, sizeof(buf)) == STDIC_OK);
    assert(strcmp(buf, "zh-Hant-TW") == 0);

    /* Locale identification from parsed id. */
    assert(stdic_locale_parse("en-Latn-US", &id) == STDIC_OK);
    assert(stdic_locale_language(&id, buf, sizeof(buf)));
    assert(strcmp(buf, "en") == 0);
    assert(stdic_locale_script(&id, buf, sizeof(buf)));
    assert(strcmp(buf, "Latn") == 0);
    assert(stdic_locale_territory(&id, buf, sizeof(buf)));
    assert(strcmp(buf, "US") == 0);
    assert(stdic_locale_parse("zh-Hant", &id) == STDIC_OK);
    assert(stdic_locale_territory(&id, buf, sizeof(buf)) == false); /* no territory */

    /* Minimize: inverse of maximize. */
    assert(stdic_locale_minimize("en-Latn-US", buf, sizeof(buf)) == STDIC_OK);
    assert(strcmp(buf, "en") == 0);
    assert(stdic_locale_minimize("zh-Hant-TW", buf, sizeof(buf)) == STDIC_OK);
    assert(strcmp(buf, "zh-Hant") == 0);
    /* Root cannot be minimized further. */
    assert(stdic_locale_minimize("root", buf, sizeof(buf)) == STDIC_OK);
    assert(strcmp(buf, "root") == 0);

    assert(stdic_locale_display_name("en", "de-DE", buf, sizeof(buf)) == STDIC_OK);
    assert(strcmp(buf, "German (Germany)") == 0);
    assert(stdic_locale_text_direction("en") == STDIC_TEXT_DIRECTION_LTR);
    assert(stdic_locale_text_direction("ar") == STDIC_TEXT_DIRECTION_RTL);
    assert(stdic_locale_text_direction("unknowable") == STDIC_TEXT_DIRECTION_LTR);
    printf("[PASS] test_locale\n");
}

/* ── normalization ────────────────────────────────────────────────── */

static void test_normalization(void)
{
    sucs_ex_char_t out[16];
    size_t on;
    const sucs_ex_char_t dec[] = {0x65, 0x301};
    const sucs_ex_char_t comp[] = {0xE9};
    sucs_ex_char_t sa[16], sb[16];

    assert(stdic_normalize(STDIC_NORM_NFC, dec, 2, out, 16, &on) == STDIC_OK);
    assert(on == 1u && out[0] == 0xE9);
    assert(stdic_normalize(STDIC_NORM_NFD, comp, 1, out, 16, &on) == STDIC_OK);
    assert(on == 2u && out[0] == 0x65 && out[1] == 0x301);
    assert(stdic_is_normalized(STDIC_NORM_NFC, comp, 1));
    assert(!stdic_is_normalized(STDIC_NORM_NFC, dec, 2));
    assert(stdic_is_normalized(STDIC_NORM_NFD, dec, 2));
    /* Compatibility forms: NFKC/NFKD are supported via SUCF compat table.
     * é has no compatibility mapping, so NFKC == NFC and NFKD == NFD. */
    assert(stdic_normalize(STDIC_NORM_NFKC, comp, 1, out, 16, &on) == STDIC_OK);
    assert(on == 1u && out[0] == 0xE9);
    assert(stdic_normalize(STDIC_NORM_NFKD, comp, 1, out, 16, &on) == STDIC_OK);
    assert(on == 2u && out[0] == 0x65 && out[1] == 0x301);
    assert(stdic_is_normalized(STDIC_NORM_NFKC, comp, 1));
    assert(stdic_is_normalized(STDIC_NORM_NFKD, dec, 2));
    assert(stdic_string_canonical_equal(comp, 1, dec, 2, sa, 16, sb, 16));
    assert(!stdic_string_canonical_equal(comp, 1,
        (const sucs_ex_char_t[]){0x41}, 1, sa, 16, sb, 16));
    printf("[PASS] test_normalization\n");
}

/* ── break ────────────────────────────────────────────────────────── */

static void test_break(void)
{
    stdic_break_iterator_t it;
    size_t s, e, offsets[16], count;

    {
        const sucs_ex_char_t t[] = {0x65, 0x301, 0x78}; /* e + acute, x */
        assert(stdic_break_init(&it, "en", STDIC_BREAK_GRAPHEME, t, 3) == STDIC_OK);
        assert(stdic_break_next(&it, &s, &e) && s == 0u && e == 2u);
        assert(stdic_break_next(&it, &s, &e) && s == 2u && e == 3u);
        assert(!stdic_break_next(&it, &s, &e));
        assert(stdic_break_segment_count("en", STDIC_BREAK_GRAPHEME, t, 3) == 2u);
    }
    {
        sucs_ex_char_t t[32]; size_t tn;
        ascii_cps("hello world", t, &tn);
        assert(stdic_break_segment_count("en", STDIC_BREAK_WORD, t, tn) == 3u);
        assert(stdic_break_boundaries("en", STDIC_BREAK_WORD, t, tn,
                                      offsets, 16, &count) == STDIC_OK);
        assert(count == 3u && offsets[0] == 5u && offsets[1] == 6u && offsets[2] == 11u);
        assert(stdic_break_segment_count("en", STDIC_BREAK_LINE, t, tn) == 3u);
    }
    {
        sucs_ex_char_t t[32]; size_t tn;
        ascii_cps("Hi. Bye", t, &tn);
        assert(stdic_break_segment_count("en", STDIC_BREAK_SENTENCE, t, tn) == 2u);
    }
    assert(stdic_break_init(&it, "en--US", STDIC_BREAK_WORD,
                            (const sucs_ex_char_t[]){0x61}, 1) == STDIC_ERR_BAD_TAG);
    assert(stdic_break_segment_count("en", STDIC_BREAK_WORD, NULL, 0) == 0u);
    assert(stdic_break_init(&it, NULL, STDIC_BREAK_GRAPHEME, NULL, 0) == STDIC_OK);
    assert(!stdic_break_next(&it, &s, &e));
    printf("[PASS] test_break\n");
}

/* ── collation ────────────────────────────────────────────────────── */

static void test_collation(void)
{
    sucs_ex_char_t a[32], b[32];
    size_t an, bn;
    int r = 0;
    stdic_collation_options_t opt;
    suts_suca_weight_t bufa[256], bufb[256];
    suts_suca_key_t ka, kb;

    ascii_cps("apple", a, &an);
    ascii_cps("apply", b, &bn);
    assert(stdic_collation_compare("en", NULL, a, an, b, bn, &r) == STDIC_OK);
    assert(r < 0);
    ascii_cps("Apple", b, &bn);
    assert(stdic_collation_equal_primary("en", NULL, a, an, b, bn));
    assert(stdic_collation_compare("en", NULL, a, an, b, bn, &r) == STDIC_OK);
    assert(r < 0); /* tertiary: lower case first */

    assert(stdic_collation_options("en", NULL, &opt) == STDIC_OK);
    assert(opt.suca.strength == SUTS_SUCA_STRENGTH_TERTIARY);

    ka.data = bufa; ka.capacity = 256; ka.length = 0;
    kb.data = bufb; kb.capacity = 256; kb.length = 0;
    ascii_cps("apple", a, &an);
    assert(stdic_collation_key("en", NULL, a, an, bufa, 256, &ka) == STDIC_OK);
    assert(ka.length > 0u);
    ascii_cps("apply", b, &bn);
    assert(stdic_collation_key("en", NULL, b, bn, bufb, 256, &kb) == STDIC_OK);
    assert(suts_suca_compare_keys(&ka, &kb) < 0);

    {
        stdic_ustring_t items[3];
        sucs_ex_char_t p1[] = {'p','e','a','r'};
        sucs_ex_char_t p2[] = {'a','p','p','l','e'};
        sucs_ex_char_t p3[] = {'A','p','p','l','e'};
        items[0] = STDIC_USTRING(p1, 4);
        items[1] = STDIC_USTRING(p2, 5);
        items[2] = STDIC_USTRING(p3, 5);
        assert(stdic_collation_sort("en", NULL, items, 3) == STDIC_OK);
        assert(items[0].data == p2);
        assert(items[2].data == p1);
    }
    assert(stdic_collation_compare("en", NULL, NULL, 1, b, bn, &r) == STDIC_ERR_INVALID_ARG);
    printf("[PASS] test_collation\n");
}

/* ── encoding (SUTF-8 / vSUTF only) ───────────────────────────────── */

static void test_encoding(void)
{
    uint8_t bytes[16];
    sucs_ex_char_t cps[8];
    size_t w, used, on;
    sucs_ex_char_t cp = 0;

    /* SUTF-8 lengths: Base SUCS regimes. */
    assert(stdic_encoding_length(0x41, 0) == 1u);
    assert(stdic_encoding_length(0xE9, 0) == 2u);
    assert(stdic_encoding_length(0x110000, 0) == 5u);
    assert(stdic_encoding_length(0x4000000, 0) == 6u);
    /* SUTF-8 cannot hold ExtSUCS above the Base space; vSUTF can. */
    assert(stdic_encoding_length(0x80000000ULL, 0) == 0u);
    assert(stdic_encoding_length(0x80000000ULL, 1) == 9u);
    /* Trap range is unencodable in both. */
    assert(stdic_encoding_length(0x7FFFFFF5ULL, 1) == 0u);

    assert(stdic_encoding_encode_cp(0xE9, 0, bytes, sizeof(bytes), &w) == STDIC_OK);
    assert(w == 2u && bytes[0] == 0xC3 && bytes[1] == 0xA9);
    assert(stdic_encoding_decode_cp(bytes, w, 0, &cp, &used) == STDIC_OK);
    assert(cp == 0xE9 && used == 2u);

    assert(stdic_encoding_encode_cp(0x110000, 0, bytes, sizeof(bytes), &w) == STDIC_OK);
    assert(w == 5u && bytes[0] == 0xF8);
    assert(stdic_encoding_decode_cp(bytes, w, 0, &cp, &used) == STDIC_OK && cp == 0x110000);

    assert(stdic_encoding_encode_cp(0x80000000ULL, 1, bytes, sizeof(bytes), &w) == STDIC_OK);
    assert(w == 9u && bytes[0] == 0xFE);
    assert(stdic_encoding_decode_cp(bytes, w, 1, &cp, &used) == STDIC_OK && cp == 0x80000000ULL);
    assert(stdic_encoding_encode_cp(0x80000000ULL, 0, bytes, sizeof(bytes), &w) == STDIC_ERR_INVALID_ARG);
    assert(stdic_encoding_encode_cp(0x41, 0, bytes, 0, &w) == STDIC_ERR_BUFFER_TOO_SMALL);

    {
        const sucs_ex_char_t in[] = {0x41, 0xE9, 0x4E2D};
        assert(stdic_encoding_encoded_length(in, 3, 0) == 1u + 2u + 3u);
        assert(stdic_encoding_encode(in, 3, 0, bytes, sizeof(bytes), &on) == STDIC_OK);
        assert(on == 6u);
        assert(stdic_encoding_decoded_count(bytes, on, 0) == 3u);
        assert(stdic_encoding_decode(bytes, on, 0, cps, 8, &on) == STDIC_OK);
        assert(on == 3u && cps_eq(cps, in, 3));
    }
    /* Malformed input: truncated frame, output untouched. */
    {
        const uint8_t bad[] = {0xC3};
        cps[0] = (sucs_ex_char_t)'X';
        assert(stdic_encoding_decode(bad, 1, 0, cps, 8, &on) == STDIC_ERR_INVALID_DATA);
        assert(cps[0] == (sucs_ex_char_t)'X');
        assert(stdic_encoding_decoded_count(bad, 1, 0) == (size_t)-1);
        assert(stdic_encoding_decode_cp(bad, 1, 0, &cp, &used) == STDIC_ERR_INVALID_DATA);
    }
    printf("[PASS] test_encoding\n");
}

/* ── number ───────────────────────────────────────────────────────── */

static void test_number_format(void)
{
    sucs_ex_char_t out[128];
    size_t on;
    unsigned frac = 99u;

    assert(stdic_number_format_decimal("en", NULL, "1234.5", out, 128, &on) == STDIC_OK);
    assert(cps_ascii_eq(out, on, "1,234.5"));
    assert(stdic_number_format_decimal("de", NULL, "1234.56", out, 128, &on) == STDIC_OK);
    assert(cps_ascii_eq(out, on, "1.234,56"));
    assert(stdic_number_format_integer("en", NULL, 1234, out, 128, &on) == STDIC_OK);
    assert(cps_ascii_eq(out, on, "1,234"));
    assert(stdic_number_format_percent("en", NULL, "0.5", out, 128, &on) == STDIC_OK);
    assert(cps_ascii_eq(out, on, "50%"));
    assert(stdic_number_format_currency("en", NULL, "1234.5", "USD", out, 128, &on) == STDIC_OK);
    assert(cps_ascii_eq(out, on, "$1,234.50"));
    assert(stdic_number_format_decimal_mode("en", NULL, "1.2345",
        STDIC_NUMBER_ROUND_HALF_UP, out, 128, &on) == STDIC_OK);
    assert(cps_ascii_eq(out, on, "1.235"));
    assert(stdic_number_format_infinity("en", NULL, 0, out, 128, &on) == STDIC_OK);
    assert(on == 1u && out[0] == 0x221E);
    assert(stdic_number_format_nan("en", NULL, out, 128, &on) == STDIC_OK);
    assert(cps_ascii_eq(out, on, "NaN"));
    assert(stdic_number_format_scientific("en", NULL, "0", out, 128, &on) == STDIC_OK);
    assert(on >= 1u);

    assert(stdic_number_plural("en", "1") == STDIC_PLURAL_ONE);
    assert(stdic_number_plural("en", "2") == STDIC_PLURAL_OTHER);
    assert(stdic_number_plural("en", "0") == STDIC_PLURAL_OTHER);
    assert(stdic_number_currency_fraction_digits("USD", &frac) && frac == 2u);
    assert(stdic_number_currency_fraction_digits("JPY", &frac) && frac == 0u);
    printf("[PASS] test_number_format\n");
}

static void test_number_parse(void)
{
    char out[128];
    size_t on;
    sucs_ex_char_t t[64];
    size_t tn;

    ascii_cps("1,234.5", t, &tn);
    assert(stdic_number_parse_decimal("en", NULL, t, tn, out, sizeof(out), &on) == STDIC_OK);
    assert(strcmp(out, "1234.5") == 0 && on == 6u);

    ascii_cps("1.234,56", t, &tn);
    assert(stdic_number_parse_decimal("de", NULL, t, tn, out, sizeof(out), &on) == STDIC_OK);
    assert(strcmp(out, "1234.56") == 0);

    {   /* Arabic-Indic digits parse in ar, not in en. */
        const sucs_ex_char_t ar[] = {0x661, 0x662, 0x663};
        assert(stdic_number_parse_decimal("ar", NULL, ar, 3, out, sizeof(out), &on) == STDIC_OK);
        assert(strcmp(out, "123") == 0);
        assert(stdic_number_parse_decimal("en", NULL, ar, 3, out, sizeof(out), &on) == STDIC_ERR_PARSE);
    }
    ascii_cps("50%", t, &tn);
    assert(stdic_number_parse_percent("en", NULL, t, tn, out, sizeof(out), &on) == STDIC_OK);
    assert(strcmp(out, "0.50") == 0);
    ascii_cps("12.5%", t, &tn);
    assert(stdic_number_parse_percent("en", NULL, t, tn, out, sizeof(out), &on) == STDIC_OK);
    assert(strcmp(out, "0.125") == 0);

    ascii_cps("$1,234.50", t, &tn);
    assert(stdic_number_parse_currency("en", NULL, t, tn, out, sizeof(out), &on) == STDIC_OK);
    assert(strcmp(out, "1234.50") == 0);
    ascii_cps("($1,234.50)", t, &tn);
    assert(stdic_number_parse_currency_accounting("en", NULL, t, tn, out, sizeof(out), &on) == STDIC_OK);
    assert(strcmp(out, "-1234.50") == 0);

    ascii_cps("-1,234.5", t, &tn);
    assert(stdic_number_parse_decimal("en", NULL, t, tn, out, sizeof(out), &on) == STDIC_OK);
    assert(strcmp(out, "-1234.5") == 0);

    ascii_cps("12a34", t, &tn);
    assert(stdic_number_parse_decimal("en", NULL, t, tn, out, sizeof(out), &on) == STDIC_ERR_PARSE);
    ascii_cps("1,,234", t, &tn);
    assert(stdic_number_parse_decimal("en", NULL, t, tn, out, sizeof(out), &on) == STDIC_ERR_PARSE);
    ascii_cps("1,234.5", t, &tn);
    assert(stdic_number_parse_decimal("en", NULL, t, tn, out, 3, &on) == STDIC_ERR_BUFFER_TOO_SMALL);

    /* Round trip: format de, parse de. */
    {
        sucs_ex_char_t f[64]; size_t fn;
        assert(stdic_number_format_decimal("de", NULL, "98765.25", f, 64, &fn) == STDIC_OK);
        assert(stdic_number_parse_decimal("de", NULL, f, fn, out, sizeof(out), &on) == STDIC_OK);
        assert(strcmp(out, "98765.25") == 0);
    }
    printf("[PASS] test_number_parse\n");
}

/* ── datetime ─────────────────────────────────────────────────────── */

static void test_datetime(void)
{
    stdic_datetime_t v, a, b;
    sucs_ex_char_t out[256];
    size_t on;
    int64_t diff = 0;

    memset(&v, 0, sizeof(v));
    v.year = 2026; v.month = 12; v.day = 11;
    v.hour = 15; v.minute = 4; v.second = 5;
    v.timezone_offset_minutes = -330;
    assert(stdic_datetime_valid(&v));
    assert(stdic_datetime_weekday(2026, 12, 11) == 5); /* Friday */
    assert(stdic_datetime_is_leap_year(2024));
    assert(!stdic_datetime_is_leap_year(2023));
    assert(stdic_datetime_days_in_month(2024, 2) == 29u);
    assert(stdic_datetime_days_in_month(2023, 2) == 28u);
    assert(strcmp(stdic_datetime_month_name("en-US", 11,
        SUTS_SLDF_DATE_NAME_WIDE), "December") == 0);

    assert(stdic_datetime_format_pattern("en", "yyyy-MM-dd HH:mm:ss", &v,
                                         out, 256, &on) == STDIC_OK);
    assert(cps_ascii_eq(out, on, "2026-12-11 15:04:05"));
    assert(stdic_datetime_format_pattern("en", "EEEE, MMMM d, y", &v,
                                         out, 256, &on) == STDIC_OK);
    assert(cps_ascii_eq(out, on, "Friday, December 11, 2026"));
    assert(stdic_datetime_format_date("en", SUTS_SLDF_DATE_STYLE_MEDIUM, &v,
                                      out, 256, &on) == STDIC_OK);
    assert(on > 0u);
    assert(stdic_datetime_format_datetime("en", SUTS_SLDF_DATE_STYLE_SHORT,
        SUTS_SLDF_TIME_STYLE_SHORT, &v, out, 256, &on) == STDIC_OK);
    assert(on > 0u);
    assert(stdic_datetime_format_interval("en", &v, &v,
        SUTS_SLDF_DATE_STYLE_SHORT, SUTS_SLDF_TIME_STYLE_SHORT,
        out, 256, &on) == STDIC_OK);

    /* Arithmetic across a month boundary. */
    memcpy(&a, &v, sizeof(a));
    a.year = 2026; a.month = 1; a.day = 31;
    assert(stdic_datetime_add_days(&a, 1, &b));
    assert(b.year == 2026 && b.month == 2 && b.day == 1);
    assert(stdic_datetime_add_months(&a, 1, &b));
    assert(b.month == 2 && b.day == 28); /* Jan 31 + 1mo clamps */
    assert(stdic_datetime_days_between(&a, &v, &diff));
    assert(diff == 314); /* Jan 31 -> Dec 11, 2026 */
    printf("[PASS] test_datetime\n");
}

/* ── regex ────────────────────────────────────────────────────────── */

static void test_regex(void)
{
    stdic_regex_t re;
    stdic_regex_match_t m;
    sucs_ex_char_t t[64], rep[16], out[64];
    size_t tn, on;
    stdic_regex_match_t all[8];
    size_t count;

    assert(stdic_regex_compile("a.c", 3, 0, &re) == STDIC_OK);
    ascii_cps("xabc", t, &tn);
    assert(stdic_regex_search(&re, t, tn, 0, &m) == STDIC_OK);
    assert(m.start == 1u && m.end == 4u);
    assert(stdic_regex_match_at(&re, t, tn, 1, &m) == STDIC_OK);
    assert(stdic_regex_match_at(&re, t, tn, 0, &m) == STDIC_NOT_FOUND);
    assert(stdic_regex_test(&re, t, tn));

    assert(stdic_regex_compile("Hello", 5, STDIC_REGEX_IGNORE_CASE, &re) == STDIC_OK);
    ascii_cps("say HELLO there", t, &tn);
    assert(stdic_regex_search(&re, t, tn, 0, &m) == STDIC_OK);
    assert(m.start == 4u && m.end == 9u);

    assert(stdic_regex_compile("[0-9]+", 6, 0, &re) == STDIC_OK);
    ascii_cps("a12 b3", t, &tn);
    assert(stdic_regex_find_all(&re, t, tn, 0, all, 8, &count) == STDIC_OK);
    assert(count == 2u);
    assert(all[0].start == 1u && all[0].end == 3u);
    assert(all[1].start == 5u && all[1].end == 6u);

    ascii_cps("abc123def456", t, &tn);
    ascii_cps("[$0]", rep, &on); /* on reused below as length temp */
    {
        size_t rn = on;
        assert(stdic_regex_replace(&re, t, tn, rep, rn, out, 64, &on) == STDIC_OK);
        assert(cps_ascii_eq(out, on, "abc[123]def[456]"));
    }
    /* $$ is a literal dollar. */
    {
        const sucs_ex_char_t rr[] = {'$', '$', '5'};
        ascii_cps("a1b", t, &tn);
        assert(stdic_regex_replace(&re, t, tn, rr, 3, out, 64, &on) == STDIC_OK);
        assert(cps_ascii_eq(out, on, "a$5b"));
    }
    assert(stdic_regex_compile("[", 1, 0, &re) == STDIC_ERR_PARSE);
    assert(stdic_regex_compile(NULL, 0, 0, &re) == STDIC_ERR_INVALID_ARG);
    printf("[PASS] test_regex\n");
}

/* ── bidi ─────────────────────────────────────────────────────────── */

static void test_bidi(void)
{
    const sucs_ex_char_t heb[] = {0x5D0, 0x5D1}; /* alef bet */
    const sucs_ex_char_t lat[] = {'a', 'b', 'c'};
    uint32_t scratch[16];
    suas_sdf_run_t runs[16];
    stdic_bidi_run_t out[16];
    int visual[16];
    uint8_t level = 99;
    stdic_bidi_class_t cls;
    sucs_ex_char_t paired;
    bool mirrored = false;
    int i;

    assert(stdic_bidi_classify(0x5D0, &cls) == STDIC_OK);
    assert(cls == SUAS_SDF_BIDI_R);
    assert(stdic_bidi_classify(0x80000000ULL, &cls) == STDIC_ERR_INVALID_ARG);
    assert(stdic_bidi_mirror_pair(0x28, &paired, &mirrored) == STDIC_OK);
    assert(paired == 0x29);

    assert(stdic_bidi_resolve(heb, 2, STDIC_BIDI_AUTO, scratch, runs, out,
                              visual, &level) == STDIC_OK);
    assert(level == 1);
    assert(out[0].level == 1 && out[1].level == 1);
    assert(visual[0] == 0 && visual[1] == 1);

    assert(stdic_bidi_resolve(lat, 3, STDIC_BIDI_LTR, scratch, runs, out,
                              visual, &level) == STDIC_OK);
    assert(level == 0);
    for (i = 0; i < 3; i++) {
        assert(out[i].level == 0);
        assert(visual[i] == i);
    }
    {
        const sucs_ex_char_t bad[] = {0x80000000ULL};
        assert(stdic_bidi_resolve(bad, 1, STDIC_BIDI_AUTO, scratch, runs, out,
                                  visual, &level) == STDIC_ERR_INVALID_ARG);
    }
    printf("[PASS] test_bidi\n");
}

/* ── transliteration ──────────────────────────────────────────────── */

static void test_transliteration(void)
{
    /* Caller-supplied rules only (no built-in tables in 0.1.0):
     * digraph ει must win over single ε by longest match. */
    static const sucs_ex_char_t r_ei_from[] = {0x3B5, 0x3B9};
    static const sucs_ex_char_t r_ei_to[] = {'e', 'i'};
    static const sucs_ex_char_t r_e_from[] = {0x3B5};
    static const sucs_ex_char_t r_e_to[] = {'e'};
    static const sucs_ex_char_t r_a_from[] = {0x3B1};
    static const sucs_ex_char_t r_a_to[] = {'a'};
    stdic_translit_rule_t rules[] = {
        { r_e_from, 1, r_e_to, 1 },
        { r_ei_from, 2, r_ei_to, 2 },
        { r_a_from, 1, r_a_to, 1 }
    };
    const sucs_ex_char_t in[] = {0x3B5, 0x3B9, 0x3B1, 0x3B5};
    sucs_ex_char_t out[16];
    size_t on;

    assert(stdic_transliterate(rules, 3, NULL, in, 4, out, 16, &on) == STDIC_OK);
    assert(cps_ascii_eq(out, on, "eiae"));

    {
        const sucs_ex_char_t latin[] = {'e', 'i', 'a', 'e'};
        sucs_ex_char_t back[16]; size_t bn;
        assert(stdic_transliterate_reverse(rules, 3, latin, 4, back, 16, &bn) == STDIC_OK);
        assert(bn == 4u && cps_eq(back, in, 4));
    }
    /* Unmatched codepoints pass through. */
    {
        const sucs_ex_char_t mixed[] = {0x3B1, 'x'};
        assert(stdic_transliterate(rules, 3, NULL, mixed, 2, out, 16, &on) == STDIC_OK);
        assert(on == 2u && out[0] == 'a' && out[1] == 'x');
    }
    /* Identity with no rules; invalid rule rejected; small buffer. */
    assert(stdic_transliterate(NULL, 0, NULL, in, 4, out, 16, &on) == STDIC_OK);
    assert(on == 4u && cps_eq(out, in, 4));
    {
        stdic_translit_rule_t bad[] = { { NULL, 0, r_a_to, 1 } };
        assert(stdic_transliterate(bad, 1, NULL, in, 4, out, 16, &on) == STDIC_ERR_INVALID_ARG);
    }
    out[0] = (sucs_ex_char_t)'X';
    assert(stdic_transliterate(rules, 3, NULL, in, 4, out, 2, &on) == STDIC_ERR_BUFFER_TOO_SMALL);
    assert(out[0] == (sucs_ex_char_t)'X');
    printf("[PASS] test_transliteration\n");
}

/* ── resource ─────────────────────────────────────────────────────── */

static void test_resource(void)
{
    sucs_ex_char_t out[64];
    size_t on;
    sucs_ex_char_t name_buf[16];
    stdic_resource_arg_t args[1];

    assert(stdic_resource_count() == 17u);
    assert(stdic_resource_validate() == STDIC_OK);
    assert(stdic_resource_available("en", "welcome"));
    assert(stdic_resource_available("en-US", "welcome"));
    assert(!stdic_resource_available("en", "no-such-id"));
    assert(!stdic_resource_available(NULL, "welcome"));

    assert(stdic_resource_format("en", "welcome", NULL, 0, out, 64, &on) == STDIC_OK);
    assert(cps_ascii_eq(out, on, "Welcome!"));
    assert(stdic_resource_format("root", "welcome", NULL, 0, out, 64, &on) == STDIC_OK);
    assert(cps_ascii_eq(out, on, "Hello!"));
    /* Valid but unregistered tag falls back to root messages. */
    assert(stdic_resource_format("zz", "welcome", NULL, 0, out, 64, &on) == STDIC_OK);
    assert(cps_ascii_eq(out, on, "Hello!"));
    assert(stdic_resource_format("en", "no-such-id", NULL, 0, out, 64, &on) == STDIC_NOT_FOUND);

    ascii_cps("Robert", name_buf, &on);
    args[0].name = "name";
    args[0].value = name_buf;
    args[0].value_length = on;
    assert(stdic_resource_format("en", "user", args, 1, out, 64, &on) == STDIC_OK);
    assert(cps_ascii_eq(out, on, "Hello, Robert!"));
    printf("[PASS] test_resource\n");
}

/* ── main ─────────────────────────────────────────────────────────── */

int main(void)
{
    printf("--- Running SUStdIClib 0.1.0 Unit Tests ---\n");
    test_identity();
    test_char();
    test_string();
    test_locale();
    test_normalization();
    test_break();
    test_collation();
    test_encoding();
    test_number_format();
    test_number_parse();
    test_datetime();
    test_regex();
    test_bidi();
    test_transliteration();
    test_resource();
    printf("--- ALL SUStdIClib TESTS PASSED ---\n");
    return 0;
}
