/* Host unit tests for SUTS-003 (SLDF) Phase 1 — Core locale data.
 *
 * Exercises the compiled Core registry in src/suts/suts_sldf_core.c against
 * the XML datasets in data/sldf/core/ and the public interface in
 * include/suts/suts_sldf_core.h.
 */

#include <stdio.h>
#include <assert.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#include "suts/suts_sldf_core.h"

static void test_versions(void)
{
    assert(sldf_locale_core_version_string() != NULL);
    assert(strcmp(sldf_locale_core_version_string(), "1.0.0") == 0);
    assert(strcmp(sldf_locale_data_version(), "1.0") == 0);
    assert(strcmp(sldf_locale_schema_version(), "1.0") == 0);
    printf("[PASS] test_versions\n");
}

static void test_identifier_validity(void)
{
    assert(sldf_locale_id_valid("root"));
    assert(sldf_locale_id_valid("en"));
    assert(sldf_locale_id_valid("en-US"));
    assert(sldf_locale_id_valid("zh-Hans-CN"));
    assert(sldf_locale_id_valid("es-419"));
    assert(sldf_locale_id_valid("de-DE-1901"));
    assert(sldf_locale_id_valid("lumer"));
    assert(sldf_locale_id_valid("EN-us"));

    assert(!sldf_locale_id_valid(NULL));
    assert(!sldf_locale_id_valid(""));
    assert(!sldf_locale_id_valid("e"));
    assert(!sldf_locale_id_valid("en_US"));
    assert(!sldf_locale_id_valid("en-"));
    assert(!sldf_locale_id_valid("-en"));
    assert(!sldf_locale_id_valid("en--US"));
    assert(!sldf_locale_id_valid("en-USA"));
    assert(!sldf_locale_id_valid("1en"));
    assert(!sldf_locale_id_valid("en-US-abc")); /* 3-byte variant */
    printf("[PASS] test_identifier_validity\n");
}

static void test_identifier_parse_format(void)
{
    sldf_locale_id_t id;
    char buf[80];

    assert(sldf_locale_id_parse("EN-latn-us", &id) == SUTS_SLDF_OK);
    assert(strcmp(id.language, "en") == 0);
    assert(strcmp(id.script, "Latn") == 0);
    assert(strcmp(id.territory, "US") == 0);
    assert(id.variant_count == 0u && id.is_root == 0u);
    assert(sldf_locale_id_format(&id, buf, sizeof(buf)) == SUTS_SLDF_OK);
    assert(strcmp(buf, "en-Latn-US") == 0);

    assert(sldf_locale_id_parse("root", &id) == SUTS_SLDF_OK);
    assert(id.is_root == 1u);
    assert(sldf_locale_id_format(&id, buf, sizeof(buf)) == SUTS_SLDF_OK);
    assert(strcmp(buf, "root") == 0);

    /* Variants are lower-cased and sorted, so formatting is deterministic. */
    assert(sldf_locale_id_parse("de-DE-1901-1996", &id) == SUTS_SLDF_OK);
    assert(id.variant_count == 2u);
    assert(strcmp(id.variants[0], "1901") == 0);
    assert(strcmp(id.variants[1], "1996") == 0);
    assert(sldf_locale_id_format(&id, buf, sizeof(buf)) == SUTS_SLDF_OK);
    assert(strcmp(buf, "de-DE-1901-1996") == 0);

    assert(sldf_locale_id_parse("de-DE-1996-1901", &id) == SUTS_SLDF_OK);
    assert(sldf_locale_id_format(&id, buf, sizeof(buf)) == SUTS_SLDF_OK);
    assert(strcmp(buf, "de-DE-1901-1996") == 0);

    assert(sldf_locale_id_parse("en_US", &id) == SUTS_SLDF_ERR_BAD_TAG);
    assert(sldf_locale_id_parse(NULL, &id) == SUTS_SLDF_ERR_INVALID_ARG);
    assert(sldf_locale_id_parse("en", NULL) == SUTS_SLDF_ERR_INVALID_ARG);

    assert(sldf_locale_id_parse("en-US", &id) == SUTS_SLDF_OK);
    assert(sldf_locale_id_format(&id, buf, 2u) == SUTS_SLDF_ERR_OVERFLOW);
    printf("[PASS] test_identifier_parse_format\n");
}

static void test_canonicalize_and_parents(void)
{
    char buf[80];

    assert(sldf_locale_canonicalize("EN-us", buf, sizeof(buf)) == SUTS_SLDF_OK);
    assert(strcmp(buf, "en-US") == 0);
    assert(sldf_locale_canonicalize("iw", buf, sizeof(buf)) == SUTS_SLDF_OK);
    assert(strcmp(buf, "he") == 0);
    assert(sldf_locale_canonicalize("IW-il", buf, sizeof(buf)) == SUTS_SLDF_OK);
    assert(strcmp(buf, "he-IL") == 0);
    assert(sldf_locale_canonicalize("xx-YY", buf, sizeof(buf)) == SUTS_SLDF_OK);
    assert(strcmp(buf, "xx-YY") == 0);
    assert(sldf_locale_canonicalize("EN_US", buf, sizeof(buf)) == SUTS_SLDF_OK);
    assert(strcmp(buf, "en-US") == 0);

    assert(sldf_locale_parent_tag("de-DE-1901", buf, sizeof(buf)) ==
           SUTS_SLDF_OK);
    assert(strcmp(buf, "de-DE") == 0);
    assert(sldf_locale_parent_tag("de-DE", buf, sizeof(buf)) == SUTS_SLDF_OK);
    assert(strcmp(buf, "de") == 0);
    assert(sldf_locale_parent_tag("en-Latn", buf, sizeof(buf)) == SUTS_SLDF_OK);
    assert(strcmp(buf, "en") == 0);
    assert(sldf_locale_parent_tag("en", buf, sizeof(buf)) == SUTS_SLDF_OK);
    assert(strcmp(buf, "root") == 0);
    assert(sldf_locale_parent_tag("root", buf, sizeof(buf)) ==
           SUTS_SLDF_NOT_FOUND);
    assert(sldf_locale_parent_tag("DE_de_1901", buf, sizeof(buf)) == SUTS_SLDF_OK);
    assert(strcmp(buf, "de-DE") == 0);
    assert(sldf_locale_parent_tag("IW_IL", buf, sizeof(buf)) == SUTS_SLDF_OK);
    assert(strcmp(buf, "he") == 0); /* alias resolved, then territory removed */
    assert(sldf_locale_parent_tag("EN_latn_US", buf, sizeof(buf)) == SUTS_SLDF_OK);
    assert(strcmp(buf, "en-Latn") == 0);
    assert(sldf_locale_is_ancestor("root", "en-US"));
    assert(sldf_locale_is_ancestor("en", "en-US"));
    assert(sldf_locale_is_ancestor("en-US", "en-US"));
    assert(sldf_locale_is_ancestor("EN_latn", "en-Latn-US"));
    assert(sldf_locale_is_ancestor("he", "iw-IL")); /* alias canonicalized */
    assert(sldf_locale_is_ancestor("root", "root"));
    assert(!sldf_locale_is_ancestor("en-US", "en"));
    assert(!sldf_locale_is_ancestor("de", "fr-FR"));
    assert(!sldf_locale_is_ancestor(NULL, "en"));
    assert(!sldf_locale_is_ancestor("en", NULL));
    assert(!sldf_locale_is_ancestor("not a tag", "en"));
    assert(!sldf_locale_is_ancestor("en", "not a tag"));
    printf("[PASS] test_canonicalize_and_parents\n");
}

static void test_registry_layout(void)
{
    size_t i;
    size_t n = sldf_locale_registry_count();

    assert(n >= 20u);
    assert(sldf_locale_record_at(n) == NULL);
    assert(sldf_locale_record_at((size_t)-1) == NULL);

    for (i = 1u; i < n; i++) {
        const sldf_locale_record_t* prev = sldf_locale_record_at(i - 1u);
        const sldf_locale_record_t* cur = sldf_locale_record_at(i);
        assert(prev != NULL && cur != NULL);
        assert(strcmp(prev->tag, cur->tag) < 0); /* byte-wise ascending */
    }
    printf("[PASS] test_registry_layout\n");
}

static void test_lookup(void)
{
    const sldf_locale_record_t* rec;

    rec = sldf_locale_lookup("en-US");
    assert(rec != NULL);
    assert(strcmp(rec->tag, "en-US") == 0);
    assert(strcmp(rec->parent_tag, "en") == 0);
    assert(rec->depth == 2u);
    assert(rec->has_formatting == 1u);
    assert(strcmp(rec->formatting_tag, "en-US") == 0);

    assert(sldf_locale_lookup("EN-us") == rec);
    assert(sldf_locale_lookup("iw") != NULL);
    assert(strcmp(sldf_locale_lookup("iw")->tag, "he") == 0);
    assert(strcmp(sldf_locale_lookup("iw-IL")->tag, "he-IL") == 0);
    assert(sldf_locale_lookup("xx-YY") == NULL);
    rec = sldf_locale_lookup("sr-RS");
    assert(rec != NULL);
    assert(strcmp(rec->tag, "sr-RS") == 0);
    assert(strcmp(rec->parent_tag, "sr") == 0);
    assert(rec->has_formatting == 0u); /* identity-only Core record */
    assert(sldf_locale_lookup("EN_US") == sldf_locale_lookup("en-US"));
    rec = sldf_locale_lookup("pt-BR");
    assert(rec != NULL && strcmp(rec->tag, "pt-BR") == 0);
    assert(strcmp(rec->parent_tag, "pt") == 0);
    assert(rec->has_formatting == 0u);
    rec = sldf_locale_lookup("ko-KR");
    assert(rec != NULL && strcmp(rec->tag, "ko-KR") == 0);
    assert(strcmp(rec->parent_tag, "ko") == 0);
    assert(sldf_locale_lookup(NULL) == NULL);

    rec = sldf_locale_lookup("root");
    assert(rec != NULL);
    assert(rec->id.is_root == 1u);
    assert(rec->parent == -1);
    assert(rec->has_formatting == 0u);
    printf("[PASS] test_lookup\n");
}

static void test_best_match(void)
{
    const sldf_locale_record_t* rec;

    rec = sldf_locale_best_match("de-AT");
    assert(rec != NULL);
    assert(strcmp(rec->tag, "de") == 0);

    rec = sldf_locale_best_match("en-AU");
    assert(rec != NULL);
    assert(strcmp(rec->tag, "en") == 0);

    rec = sldf_locale_best_match("en-Latn-US");
    assert(rec != NULL);
    assert(strcmp(rec->tag, "en-US") == 0);

    rec = sldf_locale_best_match("xx-YY");
    assert(rec != NULL);
    assert(rec->id.is_root == 1u);

    assert(sldf_locale_best_match("EN_US") == sldf_locale_lookup("en-US"));
    printf("[PASS] test_best_match\n");
}

static void test_match_available(void)
{
    static const char* const available[] = { "fr-FR", "de-DE", "en-GB" };

    assert(sldf_locale_match("de-AT", available, 3u) == 1);
    assert(sldf_locale_match("en-AU", available, 3u) == 2);
    assert(sldf_locale_match("DE-de", available, 3u) == 1);
    assert(sldf_locale_match("ja-JP", available, 3u) == -1);
    assert(sldf_locale_match("EN_US", available, 3u) == 2); /* `_`, case; en-GB fallback */
    assert(sldf_locale_match("de", NULL, 0u) == -1);
    printf("[PASS] test_match_available\n");
}

static void test_parent_records(void)
{
    const sldf_locale_record_t* de = sldf_locale_lookup("de-DE");
    const sldf_locale_record_t* parent = sldf_locale_parent_record(de);

    assert(parent != NULL);
    assert(strcmp(parent->tag, "de") == 0);
    assert(sldf_locale_parent_record(parent) != NULL);
    assert(sldf_locale_parent_record(parent)->id.is_root == 1u);
    assert(sldf_locale_parent_record(sldf_locale_parent_record(parent)) == NULL);
    assert(sldf_locale_parent_record(NULL) == NULL);
    printf("[PASS] test_parent_records\n");
}

static void test_formatting_bridge(void)
{
    const sldf_locale_record_t* rec;
    const sldf_locale_t* fmt;

    rec = sldf_locale_lookup("de-DE");
    fmt = sldf_locale_formatting(rec);
    assert(fmt != NULL);
    assert(strcmp(fmt->tag_key, "de-DE") == 0);

    /* A locale that inherits its formatting block from the language record. */
    fmt = sldf_locale_resolve_formatting("de-AT");
    assert(fmt != NULL);
    assert(strcmp(fmt->tag_key, "de-DE") == 0);

    fmt = sldf_locale_resolve_formatting("zh-TW");
    assert(fmt != NULL);
    assert(strcmp(fmt->tag_key, "zh-CN") == 0);

    fmt = sldf_locale_resolve_formatting("en");
    assert(fmt != NULL);
    assert(strcmp(fmt->tag_key, "en-US") == 0);

    assert(sldf_locale_formatting(sldf_locale_lookup("root")) == NULL);
    assert(sldf_locale_resolve_formatting("xx-YY") == NULL);
    assert(sldf_locale_resolve_formatting(NULL) == NULL);
    assert(sldf_locale_formatting(NULL) == NULL);
    printf("[PASS] test_formatting_bridge\n");
}

static void test_metadata(void)
{
    const sldf_locale_record_t* rec = sldf_locale_lookup("lumer");

    assert(rec != NULL);
    assert(rec->source == SUTS_SLDF_LOCALE_SOURCE_CONLANG);
    assert(rec->status == SUTS_SLDF_LOCALE_STATUS_REGULAR);
    assert(strcmp(sldf_locale_source_name(rec->source), "conlang") == 0);
    assert(strcmp(sldf_locale_status_name(rec->status), "regular") == 0);
    assert(strcmp(sldf_locale_status_name(99u), "unknown") == 0);
    assert(strcmp(sldf_locale_source_name(99u), "unknown") == 0);
    printf("[PASS] test_metadata\n");
}

static void test_validation(void)
{
    sldf_locale_validation_t v;
    suts_sldf_status_t st = sldf_locale_registry_validate(&v);

    assert(st == SUTS_SLDF_OK);
    assert(v.code == SUTS_SLDF_LOCALE_VALID_OK);
    assert(v.record == (size_t)-1);
    assert(v.message != NULL);
    assert(sldf_locale_registry_validate(NULL) == SUTS_SLDF_OK);
    printf("[PASS] test_validation\n");
}

int main(void)
{
    test_versions();
    test_identifier_validity();
    test_identifier_parse_format();
    test_canonicalize_and_parents();
    test_registry_layout();
    test_lookup();
    test_best_match();
    test_match_available();
    test_parent_records();
    test_formatting_bridge();
    test_metadata();
    test_validation();

    printf("[PASS] test_suts_sldf_core (all Phase 1 Core tests)\n");
    return 0;
}
