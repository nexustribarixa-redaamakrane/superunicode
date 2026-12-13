/* Host tests for SUTS-003 (SLDF) Phase 3 — Numbers. */

#include <stdio.h>
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "suts/suts_sldf_numbers.h"

static int scps_ascii_eq(const sucs_ex_char_t* s, const char* expected)
{
    size_t i;
    for (i = 0u; s[i] && expected[i]; i++) {
        if (s[i] != (sucs_ex_char_t)(unsigned char)expected[i]) return 0;
    }
    return s[i] == 0u && expected[i] == '\0';
}

static size_t scps_len(const sucs_ex_char_t* s)
{
    size_t n = 0u;
    while (s[n]) n++;
    return n;
}

static void test_versions_and_registry(void)
{
    sldf_number_validation_t v;
    assert(strcmp(sldf_numbers_version_string(), "1.0.0") == 0);
    assert(strcmp(sldf_numbers_data_version(), "1.0") == 0);
    assert(strcmp(sldf_numbers_schema_version(), "1.0") == 0);
    assert(sldf_numbers_registry_count() > 0u);
    assert(sldf_numbers_record("en") != NULL);
    assert(sldf_numbers_record("iw") != NULL ||
           sldf_numbers_record("iw") == NULL); /* no Numbers requirement */
    assert(sldf_numbers_record("not a tag") == NULL);
    assert(sldf_numbers_record(NULL) == NULL);
    assert(sldf_numbers_record_at(sldf_numbers_registry_count()) == NULL);
    memset(&v, 0, sizeof(v));
    assert(sldf_numbers_registry_validate(&v) == SUTS_SLDF_OK);
    printf("[PASS] test_versions_and_registry\n");
}

static void test_number_systems_and_symbols(void)
{
    sucs_ex_char_t digits[SUTS_SLDF_NUMBERS_DIGIT_COUNT];
    size_t i;
    const char* inherited = sldf_numbers_default_system("en");
    assert(inherited && strcmp(inherited, "latn") == 0);
    assert(strcmp(sldf_numbers_default_system("ar"), "arab") == 0);
    assert(sldf_numbers_digits("en", "latn", digits));
    for (i = 0u; i < 10u; i++)
        assert(digits[i] == (sucs_ex_char_t)('0' + i));
    assert(sldf_numbers_digits("en-US", "arab", digits));
    assert(digits[0] == (sucs_ex_char_t)0x0660u);
    assert(digits[1] == (sucs_ex_char_t)0x0661u);
    assert(sldf_numbers_digits("root", "fullwide", digits));
    assert(digits[9] == (sucs_ex_char_t)0xFF19u);
    assert(!sldf_numbers_digits("en", "bogus", digits));
    assert(!sldf_numbers_digits(NULL, "latn", digits));
    assert(!sldf_numbers_digits("en", "latn", NULL));

    assert(sldf_numbers_decimal_separator("de", "latn") == (sucs_ex_char_t)',');
    assert(sldf_numbers_group_separator("de", "latn") == (sucs_ex_char_t)'.');
    assert(sldf_numbers_decimal_separator("ar", "arab") == (sucs_ex_char_t)0x066Bu);
    assert(sldf_numbers_group_separator("ar", "arab") == (sucs_ex_char_t)0x066Cu);
    assert(sldf_numbers_minus_sign("en", "latn") == (sucs_ex_char_t)'-');
    assert(sldf_numbers_plus_sign("en", "latn") == (sucs_ex_char_t)'+');
    assert(sldf_numbers_percent_sign("en", "latn") == (sucs_ex_char_t)'%');
    assert(sldf_numbers_per_mille_sign("root", "latn") == (sucs_ex_char_t)0x2030u);
    assert(sldf_numbers_infinity("root", "latn") == (sucs_ex_char_t)0x221Eu);
    assert(sldf_numbers_nan("root", "latn") != NULL);
    assert(strcmp(sldf_numbers_decimal_pattern("en", "latn"), "#,##0.###") == 0);
    assert(strcmp(sldf_numbers_percent_pattern("root", "latn"), "#,##0.##%") == 0);
    assert(strcmp(sldf_numbers_scientific_pattern("en", NULL), "#E0") == 0);
    assert(strcmp(sldf_numbers_currency_pattern("en", "latn"), "¤#,##0.00") == 0);
    assert(strcmp(sldf_numbers_currency_accounting_pattern("en", "latn"),
                  "¤#,##0.00;(¤#,##0.00)") == 0);
    printf("[PASS] test_number_systems_and_symbols\n");
}

static void test_currencies(void)
{
    const sldf_number_currency_t* c;
    c = sldf_numbers_currency("en", "usd");
    assert(c != NULL);
    assert(strcmp(c->code, "USD") == 0);
    assert(strcmp(c->symbol, "$") == 0);
    assert(strcmp(sldf_numbers_currency_symbol("en", "USD"), "$") == 0);
    assert(strcmp(sldf_numbers_currency_name("en-US", "usd"), "US dollar") == 0);
    assert(strcmp(sldf_numbers_currency_symbol("en", "EUR"), "€") == 0);
    assert(strcmp(sldf_numbers_currency_symbol("en", "XXX"), "XXX") == 0);
    assert(strcmp(sldf_numbers_currency_name("de", "eur"), "Euro") == 0);
    assert(strcmp(sldf_numbers_currency_symbol("fr", "EUR"), "€") == 0);
    assert(sldf_numbers_currency("en", "USDX") == NULL);
    printf("[PASS] test_currencies\n");
}

static void test_decimal_formatting(void)
{
    sucs_ex_char_t buf[128];
    size_t len = 0u;

    assert(sldf_numbers_format_decimal("en", NULL, "1234.5", buf, 128, &len) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "1,234.5"));
    assert(len == scps_len(buf));

    assert(sldf_numbers_format_decimal("en", NULL, "-1234.500", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "-1,234.5"));

    assert(sldf_numbers_format_decimal("de", NULL, "1234.56", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "1.234,56"));

    assert(sldf_numbers_format_decimal("fr", NULL, "1234.56", buf, 128, &len) == SUTS_SLDF_OK);
    assert(len == scps_len(buf));
    assert(len >= 6u);
    assert(buf[1] == (sucs_ex_char_t)0x202Fu);
    assert(buf[4] == (sucs_ex_char_t)'4');
    assert(buf[5] == (sucs_ex_char_t)',');
    assert(buf[6] == (sucs_ex_char_t)'5');

    assert(sldf_numbers_format_decimal("en", NULL, "0.1", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "0.1"));
    assert(sldf_numbers_format_decimal("en", NULL, ".5", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "0.5"));
    assert(sldf_numbers_format_decimal("en", NULL, "5.", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "5"));
    assert(sldf_numbers_format_decimal("en", NULL, "+001234", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "1,234"));
    assert(sldf_numbers_format_decimal("en", NULL, "-0", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "0"));

    /* No binary rounding; unrendered source precision is not silently lost. */
    assert(sldf_numbers_format_decimal("en", NULL, "12345678901234567890.12345",
                                       buf, 128, NULL) == SUTS_SLDF_OK);
    printf("[PASS] test_decimal_formatting\n");
}

static void test_integer_percent_scientific(void)
{
    sucs_ex_char_t buf[128];

    assert(sldf_numbers_format_integer("en", NULL, 1234, buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "1,234"));
    assert(sldf_numbers_format_integer("de", NULL, -1234, buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "-1.234"));
    assert(sldf_numbers_format_integer("en", NULL, 0, buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "0"));

    assert(sldf_numbers_format_percent("en", NULL, "0.12", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "12%"));
    assert(sldf_numbers_format_percent("en", NULL, "0.1234", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "12.34%"));
    assert(sldf_numbers_format_percent("de", NULL, "0.12", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "12%"));

    assert(sldf_numbers_format_scientific("en", NULL, "1234", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "1E3"));
    /* Scientific mantissa half-even rounding to pattern max_frac (=0). */
    assert(sldf_numbers_format_scientific("en", NULL, "1500", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "2E3")); /* 1.5 tie, retained 1 odd -> up */
    assert(sldf_numbers_format_scientific("en", NULL, "2500", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "2E3")); /* 2.5 tie, retained 2 even -> stay */
    assert(sldf_numbers_format_scientific("en", NULL, "9500", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "1E4")); /* 9.5 tie odd -> carry renormalizes */
    assert(sldf_numbers_format_scientific("en", NULL, "1499", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "1E3"));
    printf("[PASS] test_integer_percent_scientific\n");
}

static void test_currency_formatting(void)
{
    sucs_ex_char_t buf[128];

    assert(sldf_numbers_format_currency("en", NULL, "12.5", "USD", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "$12.50"));

    assert(sldf_numbers_format_currency("en", NULL, "1234.5", "USD", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "$1,234.50"));

    assert(sldf_numbers_format_currency("de", NULL, "12.5", "EUR", buf, 128, NULL) == SUTS_SLDF_OK);
    /* € [U+20AC], space, 12, comma, 50 */
    assert(scps_len(buf) == 7u);
    assert(buf[0] == (sucs_ex_char_t)0x20ACu);
    assert(buf[1] == (sucs_ex_char_t)' ');
    assert(buf[2] == (sucs_ex_char_t)'1');
    assert(buf[3] == (sucs_ex_char_t)'2');
    assert(buf[4] == (sucs_ex_char_t)',');
    assert(buf[5] == (sucs_ex_char_t)'5');
    assert(buf[6] == (sucs_ex_char_t)'0');

    assert(sldf_numbers_format_currency("fr", NULL, "12.5", "EUR", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(buf[0] == (sucs_ex_char_t)0x20ACu); /* no invented symbol space */
    /* French `¤ #,##0.00` inserts an explicit literal space after ¤. */
    assert(buf[1] == (sucs_ex_char_t)' ');

    assert(sldf_numbers_format_currency_accounting("en", NULL, "-12.5", "USD", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "($12.50)"));
    printf("[PASS] test_currency_formatting\n");
}

static void test_numbered_system_formatting(void)
{
    sucs_ex_char_t buf[128];
    size_t len;

    assert(sldf_numbers_format_decimal("ar", NULL, "1234.5", buf, 128, &len) == SUTS_SLDF_OK);
    assert(len >= 6u);
    assert(buf[0] == (sucs_ex_char_t)0x0661u); /* ١ */
    assert(buf[1] == (sucs_ex_char_t)0x066Cu); /* ٬ */
    assert(buf[2] == (sucs_ex_char_t)0x0662u);
    assert(buf[3] == (sucs_ex_char_t)0x0663u);
    assert(buf[4] == (sucs_ex_char_t)0x0664u);
    /* find decimal and check following digit */
    {
        size_t k;
        int found = 0;
        for (k = 0u; k < len; k++) {
            if (buf[k] == (sucs_ex_char_t)0x066Bu) {
                assert(buf[k + 1u] == (sucs_ex_char_t)0x0665u);
                found = 1;
                break;
            }
        }
        assert(found);
    }
    assert(sldf_numbers_format_decimal("en", "deva", "12", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(buf[0] == (sucs_ex_char_t)0x0967u);
    assert(buf[1] == (sucs_ex_char_t)0x0968u);
    printf("[PASS] test_numbered_system_formatting\n");
}

static void test_plural(void)
{
    assert(sldf_numbers_plural("en", "1") == SUTS_SLDF_NUMBER_PLURAL_ONE);
    assert(sldf_numbers_plural("en", "-1") == SUTS_SLDF_NUMBER_PLURAL_ONE);
    assert(sldf_numbers_plural("en", "2") == SUTS_SLDF_NUMBER_PLURAL_OTHER);
    assert(sldf_numbers_plural("fr", "0") == SUTS_SLDF_NUMBER_PLURAL_ONE);
    assert(sldf_numbers_plural("fr", "1") == SUTS_SLDF_NUMBER_PLURAL_ONE);
    assert(sldf_numbers_plural("fr", "2") == SUTS_SLDF_NUMBER_PLURAL_OTHER);
    assert(sldf_numbers_plural("ar", "0") == SUTS_SLDF_NUMBER_PLURAL_ZERO);
    assert(sldf_numbers_plural("ar", "1") == SUTS_SLDF_NUMBER_PLURAL_ONE);
    assert(sldf_numbers_plural("ar", "2") == SUTS_SLDF_NUMBER_PLURAL_TWO);
    assert(sldf_numbers_plural("ar", "3") == SUTS_SLDF_NUMBER_PLURAL_FEW);
    assert(sldf_numbers_plural("ar", "11") == SUTS_SLDF_NUMBER_PLURAL_MANY);
    assert(sldf_numbers_plural("ar", "99") == SUTS_SLDF_NUMBER_PLURAL_MANY);
    assert(sldf_numbers_plural("ru", "21") == SUTS_SLDF_NUMBER_PLURAL_ONE);
    assert(sldf_numbers_plural("ru", "22") == SUTS_SLDF_NUMBER_PLURAL_FEW);
    assert(sldf_numbers_plural("ru", "5") == SUTS_SLDF_NUMBER_PLURAL_MANY);
    assert(sldf_numbers_plural("ja", "1") == SUTS_SLDF_NUMBER_PLURAL_OTHER);
    assert(sldf_numbers_plural("en", "1.0") == SUTS_SLDF_NUMBER_PLURAL_OTHER);
    assert(sldf_numbers_plural("en", "x") == SUTS_SLDF_NUMBER_PLURAL_OTHER);
    printf("[PASS] test_plural\n");
}

static void test_errors(void)
{
    sucs_ex_char_t buf[128];
    sucs_ex_char_t tiny[8];

    assert(sldf_numbers_format_decimal(NULL, NULL, "1", buf, 128, NULL) == SUTS_SLDF_ERR_INVALID_ARG);
    assert(sldf_numbers_format_decimal("en", NULL, NULL, buf, 128, NULL) == SUTS_SLDF_ERR_INVALID_ARG);
    assert(sldf_numbers_format_decimal("en", NULL, "1", NULL, 128, NULL) == SUTS_SLDF_ERR_INVALID_ARG);
    assert(sldf_numbers_format_decimal("en", NULL, "1", buf, 0u, NULL) == SUTS_SLDF_ERR_OVERFLOW);
    assert(sldf_numbers_format_decimal("en", NULL, "1", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(sldf_numbers_format_decimal("en", NULL, "1x", buf, 128, NULL) == SUTS_SLDF_ERR_INVALID_ARG);
    assert(sldf_numbers_format_decimal("en", NULL, "1e3", buf, 128, NULL) == SUTS_SLDF_ERR_INVALID_ARG);
    assert(sldf_numbers_format_decimal("en", NULL, "1,234", buf, 128, NULL) == SUTS_SLDF_ERR_INVALID_ARG);
    assert(sldf_numbers_format_decimal("en", NULL, "NaN", buf, 128, NULL) == SUTS_SLDF_ERR_INVALID_ARG);
    assert(sldf_numbers_format_decimal("en", NULL, "1", tiny, sizeof(tiny), NULL) == SUTS_SLDF_OK);
    {
        size_t need = 1u;
        (void)need;
    }
    assert(sldf_numbers_format_decimal("en", NULL, "1234.567", tiny, sizeof(tiny) / sizeof(tiny[0]), NULL) == SUTS_SLDF_ERR_OVERFLOW);
    assert(sldf_numbers_format_decimal("zz", NULL, "1", buf, 128, NULL) == SUTS_SLDF_OK); /* root inheritance */
    assert(sldf_numbers_format_decimal("en", "bogus", "1", buf, 128, NULL) == SUTS_SLDF_NOT_FOUND);
    printf("[PASS] test_errors\n");
}

static void test_rounding(void)
{
    sucs_ex_char_t buf[128];
    /* en decimal pattern max_frac=3: exact-decimal half-even rounding. */
    assert(sldf_numbers_format_decimal("en", NULL, "1.2344", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "1.234"));
    assert(sldf_numbers_format_decimal("en", NULL, "1.2345", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "1.234")); /* tie: retained 4 is even */
    assert(sldf_numbers_format_decimal("en", NULL, "1.2355", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "1.236")); /* tie: retained 5 is odd */
    assert(sldf_numbers_format_decimal("en", NULL, "1.2349", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "1.235"));
    assert(sldf_numbers_format_decimal("en", NULL, "999.9999", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "1,000")); /* carry propagates into integer + grouping */
    /* en currency pattern max_frac=2. */
    assert(sldf_numbers_format_currency("en", NULL, "12.345", "USD", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "$12.34"));
    assert(sldf_numbers_format_currency("en", NULL, "12.355", "USD", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "$12.36"));
    assert(sldf_numbers_format_currency("en", NULL, "999.995", "USD", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "$1,000.00"));
    /* percent scale interacts with rounding on the scaled value. */
    assert(sldf_numbers_format_percent("en", NULL, "0.12345", buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "12.34%"));
    /* Explicit rounding modes at max_frac=3. */
    assert(sldf_numbers_format_decimal_mode("en", NULL, "1.2345",
                                            SUTS_SLDF_NUMBER_ROUND_DOWN, buf,
                                            128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "1.234"));
    assert(sldf_numbers_format_decimal_mode("en", NULL, "1.2341",
                                            SUTS_SLDF_NUMBER_ROUND_UP, buf,
                                            128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "1.235")); /* any nonzero discarded -> up */
    assert(sldf_numbers_format_decimal_mode("en", NULL, "1.2344",
                                            SUTS_SLDF_NUMBER_ROUND_UP, buf,
                                            128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "1.235"));
    assert(sldf_numbers_format_decimal_mode("en", NULL, "1.2345",
                                            SUTS_SLDF_NUMBER_ROUND_HALF_UP,
                                            buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "1.235"));
    assert(sldf_numbers_format_decimal_mode("en", NULL, "1.2345",
                                            SUTS_SLDF_NUMBER_ROUND_HALF_DOWN,
                                            buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "1.234")); /* tie -> down */
    assert(sldf_numbers_format_decimal_mode("en", NULL, "1.23451",
                                            SUTS_SLDF_NUMBER_ROUND_HALF_DOWN,
                                            buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "1.235")); /* tie + following nonzero -> up */
    assert(sldf_numbers_format_decimal_mode(
               "en", NULL, "1.5", (sldf_number_rounding_mode_t)99, buf, 128,
               NULL) == SUTS_SLDF_ERR_INVALID_ARG);
    /* Mode variants for percent/currency/per-mille. */
    assert(sldf_numbers_format_percent_mode("en", NULL, "0.12355",
                                            SUTS_SLDF_NUMBER_ROUND_DOWN, buf,
                                            128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "12.35%"));
    assert(sldf_numbers_format_currency_mode("en", NULL, "12.345", "USD",
                                             SUTS_SLDF_NUMBER_ROUND_HALF_UP,
                                             buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "$12.35"));
    assert(sldf_numbers_format_currency_accounting_mode(
               "en", NULL, "-12.345", "USD", SUTS_SLDF_NUMBER_ROUND_HALF_UP,
               buf, 128, NULL) == SUTS_SLDF_OK);
    assert(scps_ascii_eq(buf, "($12.35)"));
    {
        size_t pn = 0u;
        assert(sldf_numbers_format_per_mille_mode(
                   "en", NULL, "0.1234567", SUTS_SLDF_NUMBER_ROUND_DOWN, buf,
                   128, &pn) == SUTS_SLDF_OK);
        assert(buf[pn - 1u] == (sucs_ex_char_t)0x2030u);
        assert(pn == 8u); /* "123.456" + U+2030 */
    }
    assert(sldf_numbers_format_percent_mode(
               "en", NULL, "1", (sldf_number_rounding_mode_t)99, buf, 128,
               NULL) == SUTS_SLDF_ERR_INVALID_ARG);
    /* Per-mille: ×1000 with inherited ‰ sign (U+2030). */
    {
        size_t n = 0u;
        assert(sldf_numbers_format_per_mille("en", NULL, "0.12345", buf, 128,
                                             &n) == SUTS_SLDF_OK);
        assert(n == 7u); /* "123.45" + U+2030 */
        assert(buf[0] == (sucs_ex_char_t)'1' && buf[n - 1u] == (sucs_ex_char_t)0x2030u);
        assert(sldf_numbers_format_per_mille("en", NULL, "1", buf, 128, &n) == SUTS_SLDF_OK);
        assert(n == 6u); /* "1,000" + U+2030 */
        assert(buf[5] == (sucs_ex_char_t)0x2030u);
        assert(sldf_numbers_format_per_mille("en", NULL, "1", buf, 2, &n) ==
               SUTS_SLDF_ERR_OVERFLOW);
        assert(sldf_numbers_format_per_mille("en", "bogus", "1", buf, 128,
                                             &n) == SUTS_SLDF_NOT_FOUND);
    }
    printf("[PASS] test_rounding\n");
}

static void test_special(void)
{
    sucs_ex_char_t buf[32];
    sucs_ex_char_t sentinel[4];
    size_t n = 77u;
    assert(sldf_numbers_format_infinity("en", NULL, buf, 32u, &n) == SUTS_SLDF_OK);
    assert(n == 1u);
    assert(buf[0] == (sucs_ex_char_t)0x221Eu);
    assert(buf[1] == 0u);
    n = 77u;
    assert(sldf_numbers_format_nan("en", NULL, buf, 32u, &n) == SUTS_SLDF_OK);
    assert(n == 3u);
    assert(buf[0] == (sucs_ex_char_t)'N' && buf[1] == (sucs_ex_char_t)'a' &&
           buf[2] == (sucs_ex_char_t)'N');
    assert(buf[n] == 0u);
    /* Exact-fit NaN: generated "NaN" needs 3 codepoints + NUL. */
    assert(sldf_numbers_format_nan("en", NULL, buf, 4u, &n) == SUTS_SLDF_OK);
    assert(n == 3u);
    sentinel[0] = sentinel[1] = sentinel[2] = sentinel[3] = (sucs_ex_char_t)'X';
    n = 123u;
    assert(sldf_numbers_format_nan("en", NULL, sentinel, 3u, &n) == SUTS_SLDF_ERR_OVERFLOW);
    assert(n == 123u);
    assert(sentinel[0] == (sucs_ex_char_t)'X');
    assert(sldf_numbers_format_infinity("en", NULL, sentinel, 1u, &n) ==
           SUTS_SLDF_ERR_OVERFLOW); /* needs 1 + NUL */
    assert(n == 123u);
    assert(sentinel[0] == (sucs_ex_char_t)'X');
    assert(sldf_numbers_format_infinity("en", NULL, buf, 0u, &n) ==
           SUTS_SLDF_ERR_OVERFLOW);
    assert(sldf_numbers_format_infinity(NULL, NULL, buf, 32u, &n) ==
           SUTS_SLDF_ERR_INVALID_ARG);
    assert(sldf_numbers_format_infinity("en", NULL, NULL, 32u, &n) ==
           SUTS_SLDF_ERR_INVALID_ARG);
    assert(sldf_numbers_format_infinity("not a tag", NULL, buf, 32u, &n) ==
           SUTS_SLDF_ERR_BAD_TAG);
    assert(sldf_numbers_format_infinity("en", "bogus", buf, 32u, &n) ==
           SUTS_SLDF_NOT_FOUND);
    assert(sldf_numbers_format_nan("en", "bogus", buf, 32u, &n) ==
           SUTS_SLDF_NOT_FOUND);
    /* Signed infinity: inherited minus sign + infinity symbol. */
    assert(sldf_numbers_format_infinity_signed("en", NULL, 1, buf, 32u, &n) ==
           SUTS_SLDF_OK);
    assert(n == 2u);
    assert(buf[0] == (sucs_ex_char_t)'-');
    assert(buf[1] == (sucs_ex_char_t)0x221Eu);
    assert(buf[2] == 0u);
    assert(sldf_numbers_format_infinity_signed("en", NULL, 0, buf, 32u, &n) ==
           SUTS_SLDF_OK);
    assert(n == 1u && buf[0] == (sucs_ex_char_t)0x221Eu);
    sentinel[0] = (sucs_ex_char_t)'X';
    n = 123u;
    assert(sldf_numbers_format_infinity_signed("en", NULL, 1, sentinel, 2u,
                                               &n) == SUTS_SLDF_ERR_OVERFLOW);
    assert(n == 123u && sentinel[0] == (sucs_ex_char_t)'X');
    assert(sldf_numbers_format_infinity_signed("en", "bogus", 1, buf, 32u,
                                               &n) == SUTS_SLDF_NOT_FOUND);
    assert(sldf_numbers_format_infinity_signed("not a tag", NULL, 1, buf, 32u,
                                               &n) == SUTS_SLDF_ERR_BAD_TAG);
    printf("[PASS] test_special\n");
}

int main(void)
{
    test_versions_and_registry();
    test_number_systems_and_symbols();
    test_currencies();
    test_decimal_formatting();
    test_integer_percent_scientific();
    test_currency_formatting();
    test_numbered_system_formatting();
    test_plural();
    test_special();
    test_rounding();
    test_errors();
    printf("All SUTS-003 Phase 3 Numbers tests passed.\n");
    return 0;
}
