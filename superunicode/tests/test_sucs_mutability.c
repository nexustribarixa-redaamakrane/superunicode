#include <stdio.h>
#undef NDEBUG
#include <assert.h>
#include <string.h>
#include <stdbool.h>
#include "superunicode/superunicode.h"

static void assert_suvmp_name(const sucs_suvmp_registry_t *reg,
                              sucs_version_t               version,
                              sucs_char_t                  cp,
                              const char                  *expected) {
    uint16_t len = 0u;
    const char *got = sucs_suvmp_get_name(reg, version, cp, &len);
    assert(got != NULL);
    assert(len == (uint16_t)strlen(expected));
    assert(memcmp(got, expected, len) == 0);

    char buf[128];
    uint16_t copied = sucs_suvmp_get_name_copy(reg, version, cp, buf, sizeof(buf));
    assert(copied == len);
    assert(strcmp(buf, expected) == 0);
}

void test_policy_identity_and_versions(void) {
    assert(strcmp(sucs_suvmp_policy_name(), "SuperUnicode Versioned Mutability Policy") == 0);
    assert(strcmp(sucs_suvmp_policy_acronym(), "SUVMP") == 0);
    assert(strcmp(SUCS_MUTABILITY_POLICY_ANTITHESIS_OF, "Unicode Stability Policy") == 0);

    assert(SUCS_VERSION_CURRENT == SUCS_VERSION_0_1_0);

    sucs_version_t v = SUCS_VERSION_PACK(0u, 1u, 0u);
    assert(v == SUCS_VERSION_0_1_0);
    assert(SUCS_VERSION_MAJOR(v) == 0u);
    assert(SUCS_VERSION_MINOR(v) == 1u);
    assert(SUCS_VERSION_PATCH(v) == 0u);

    assert(strcmp(sucs_suvmp_reason_name(SUCS_SUVMP_REASON_WRONG_NAME), "WRONG_NAME") == 0);
    assert(strcmp(sucs_suvmp_action_name(SUCS_SUVMP_ACTION_RELOCATE), "RELOCATE") == 0);
    assert(strcmp(sucs_suvmp_state_name(SUCS_SUVMP_STATE_DELETED), "DELETED") == 0);

    printf("[PASS] test_policy_identity_and_versions\n");
}

void test_ucd18_raw_vs_suvmp_0_1_0(void) {
    /* The generated UCD baseline is SUVMP-0.1.0-effective: renames are
     * already corrected and deleted/relocated codepoints are absent. */
    const char *raw_fe18 = sucs_ucd_get_name(0xFE18u);
    assert(raw_fe18 != NULL);
    assert(memcmp(raw_fe18,
                  "PRESENTATION FORM FOR VERTICAL RIGHT WHITE LENTICULAR BRACKET",
                  sucs_ucd_name_length(0xFE18u)) == 0);
    assert(sucs_ucd_get_name(0x0149u) == NULL);
    assert(sucs_ucd_get_name(0x212Bu) == NULL);

    /* Under SUVMP 0.1.0, wrong/misrepresentative/deprecated entries are rectified. */
    sucs_suvmp_resolution_t res;

    /* 1. Wrong/misrepresentative names are RENAMED in 0.1.0. */
    assert_suvmp_name(NULL, SUCS_VERSION_0_1_0, 0xFE18u,
                      "PRESENTATION FORM FOR VERTICAL RIGHT WHITE LENTICULAR BRACKET");
    assert(sucs_suvmp_resolve(NULL, SUCS_VERSION_0_1_0, 0xFE18u, &res) == true);
    assert(res.state == SUCS_SUVMP_STATE_RENAMED);
    assert(res.reason == SUCS_SUVMP_REASON_WRONG_NAME);
    assert(res.mutated_in_version == SUCS_VERSION_0_1_0);

    assert_suvmp_name(NULL, SUCS_VERSION_0_1_0, 0x2118u, "WEIERSTRASS ELLIPTIC FUNCTION");
    assert(sucs_suvmp_resolve(NULL, SUCS_VERSION_0_1_0, 0x2118u, &res) == true);
    assert(res.state == SUCS_SUVMP_STATE_RENAMED);
    assert(res.reason == SUCS_SUVMP_REASON_MISREPRESENTATIVE);

    assert_suvmp_name(NULL, SUCS_VERSION_0_1_0, 0x034Fu,
                      "COMBINING GRAPHEME SEPARATOR INHIBITOR");
    assert_suvmp_name(NULL, SUCS_VERSION_0_1_0, 0x01A2u, "LATIN CAPITAL LETTER GHA");
    assert_suvmp_name(NULL, SUCS_VERSION_0_1_0, 0x01A3u, "LATIN SMALL LETTER GHA");
    assert_suvmp_name(NULL, SUCS_VERSION_0_1_0, 0xA015u, "YI SYLLABLE ITERATION MARK");
    assert_suvmp_name(NULL, SUCS_VERSION_0_1_0, 0xFEFFu, "BYTE ORDER MARK");

    /* Unmodified bridged characters remain active with their UCD 18.0 name. */
    assert_suvmp_name(NULL, SUCS_VERSION_0_1_0, 0x0041u, "LATIN CAPITAL LETTER A");
    assert_suvmp_name(NULL, SUCS_VERSION_0_1_0, 0x1DB00u, "LEIBNIZIAN EQUALS SIGN");

    /* 2. Deprecated characters are DELETED in 0.1.0. */
    static const sucs_char_t deleted_cps[] = {
        0x0149u, 0x0673u, 0x206Au, 0x206Bu, 0x206Cu, 0x206Du, 0x206Eu, 0x206Fu, 0xE0001u
    };
    for (size_t i = 0u; i < sizeof(deleted_cps) / sizeof(deleted_cps[0]); i++) {
        assert(sucs_suvmp_resolve(NULL, SUCS_VERSION_0_1_0, deleted_cps[i], &res) == false);
        assert(res.state == SUCS_SUVMP_STATE_DELETED);
        assert(res.reason == SUCS_SUVMP_REASON_DEPRECATED);
        assert(res.mutated_in_version == SUCS_VERSION_0_1_0);
        assert(sucs_suvmp_get_name(NULL, SUCS_VERSION_0_1_0, deleted_cps[i], NULL) == NULL);
        assert(sucs_suvmp_is_allocated(NULL, SUCS_VERSION_0_1_0, deleted_cps[i]) == false);
        assert(sucs_suvmp_follow_relocation(NULL, SUCS_VERSION_0_1_0, deleted_cps[i]) ==
               SUCS_INVALID_CODEPOINT);
    }

    /* 3. Misplaced duplicate is RELOCATED from 0x212B to 0x00120020 in 0.1.0. */
    assert(sucs_suvmp_resolve(NULL, SUCS_VERSION_0_1_0, 0x212Bu, &res) == false);
    assert(res.state == SUCS_SUVMP_STATE_RELOCATED_FROM);
    assert(res.redirect_cp == 0x00120020u);
    assert(sucs_suvmp_follow_relocation(NULL, SUCS_VERSION_0_1_0, 0x212Bu) == 0x00120020u);

    assert(sucs_suvmp_resolve(NULL, SUCS_VERSION_0_1_0, 0x00120020u, &res) == true);
    assert(res.state == SUCS_SUVMP_STATE_RELOCATED_TO);
    assert(res.origin_cp == 0x212Bu);
    assert_suvmp_name(NULL, SUCS_VERSION_0_1_0, 0x00120020u,
                      "DEPRECATED ANGSTROM SIGN ARCHIVE");

    /* 4. Native SU allocations controlled by version 0.1.0. */
    assert_suvmp_name(NULL, SUCS_VERSION_0_1_0, 0x00120000u, "SUCS PROTOTYPE SEAL");
    assert_suvmp_name(NULL, SUCS_VERSION_0_1_0, 0x00120001u, "SUCS VERSION MARKER");

    printf("[PASS] test_ucd18_raw_vs_suvmp_0_1_0\n");
}

void test_custom_registry_version_evolution_and_guards(void) {
    sucs_suvmp_rule_t buf[16];
    sucs_suvmp_registry_t reg;
    assert(sucs_suvmp_registry_init(&reg, buf, 16u, true) == SUCS_SUVMP_OK);

    const sucs_version_t v1 = SUCS_VERSION_PACK(0u, 1u, 0u);
    const sucs_version_t v2 = SUCS_VERSION_PACK(0u, 1u, 1u);
    const sucs_version_t v3 = SUCS_VERSION_PACK(0u, 1u, 2u);
    const sucs_version_t v4 = SUCS_VERSION_PACK(0u, 2u, 0u);

    /* Insert intentionally out of version order to verify chronological sorting. */
    assert(sucs_suvmp_relocate(&reg, v3, 0x00130001u, 0x00130002u, NULL,
                               SUCS_SUVMP_REASON_REORGANIZED) == SUCS_SUVMP_OK);
    assert(sucs_suvmp_allocate(&reg, v1, 0x00130000u, "NATIVE GLYPH ONE") == SUCS_SUVMP_OK);
    assert(sucs_suvmp_rename(&reg, v4, 0x00130002u, "NATIVE GLYPH FINAL",
                             SUCS_SUVMP_REASON_WRONG_NAME) == SUCS_SUVMP_OK);
    assert(sucs_suvmp_relocate(&reg, v2, 0x00130000u, 0x00130001u, NULL,
                               SUCS_SUVMP_REASON_REORGANIZED) == SUCS_SUVMP_OK);

    /* v1: allocated at 0x00130000 */
    assert_suvmp_name(&reg, v1, 0x00130000u, "NATIVE GLYPH ONE");
    assert(sucs_suvmp_follow_relocation(&reg, v1, 0x00130000u) == 0x00130000u);

    /* v2: relocated to 0x00130001 with name preserved */
    assert_suvmp_name(&reg, v2, 0x00130001u, "NATIVE GLYPH ONE");
    assert(sucs_suvmp_follow_relocation(&reg, v2, 0x00130000u) == 0x00130001u);

    /* v3: chained relocation 0x00130000 -> 0x00130001 -> 0x00130002, name preserved */
    assert_suvmp_name(&reg, v3, 0x00130002u, "NATIVE GLYPH ONE");
    assert(sucs_suvmp_follow_relocation(&reg, v3, 0x00130000u) == 0x00130002u);

    sucs_suvmp_resolution_t res;
    assert(sucs_suvmp_resolve(&reg, v3, 0x00130002u, &res) == true);
    assert(res.state == SUCS_SUVMP_STATE_RELOCATED_TO);
    assert(res.origin_cp == 0x00130000u);

    /* v4: renamed in place at 0x00130002, then deleted and reclaimed */
    assert_suvmp_name(&reg, v4, 0x00130002u, "NATIVE GLYPH FINAL");
    assert(sucs_suvmp_resolve(&reg, v4, 0x00130002u, &res) == true);
    assert(res.state == SUCS_SUVMP_STATE_RENAMED);
    assert(res.origin_cp == 0x00130000u);

    assert(sucs_suvmp_delete(&reg, v4, 0x00130002u, SUCS_SUVMP_REASON_DEPRECATED) == SUCS_SUVMP_OK);
    assert(sucs_suvmp_is_allocated(&reg, v4, 0x00130002u) == false);

    const sucs_version_t v5 = SUCS_VERSION_PACK(0u, 3u, 0u);
    assert(sucs_suvmp_allocate(&reg, v5, 0x00130002u, "RECLAIMED GLYPH") == SUCS_SUVMP_OK);
    assert_suvmp_name(&reg, v5, 0x00130002u, "RECLAIMED GLYPH");

    /* Historical query at v1 still returns v1 truth */
    assert_suvmp_name(&reg, v1, 0x00130000u, "NATIVE GLYPH ONE");
    assert(sucs_suvmp_is_allocated(&reg, v1, 0x00130002u) == false);

    /* Boundary and validation guards */
    assert(sucs_suvmp_allocate(&reg, v5, SUCS_KERNEL_TRAP_MIN, "BAD") ==
           SUCS_SUVMP_ERR_TRAP_OR_SENTINEL);
    assert(sucs_suvmp_allocate(&reg, v5, SUCS_INVALID_CODEPOINT, "BAD") ==
           SUCS_SUVMP_ERR_TRAP_OR_SENTINEL);
    assert(sucs_suvmp_allocate(&reg, v5, 0x80000000u, "BAD") ==
           SUCS_SUVMP_ERR_INVALID_CP);
    assert(sucs_suvmp_relocate(&reg, v5, 0x00130005u, 0x00130005u, NULL,
                               SUCS_SUVMP_REASON_REORGANIZED) == SUCS_SUVMP_ERR_INVALID_ARG);
    assert(sucs_suvmp_rename(&reg, v5, 0x00130005u, "", SUCS_SUVMP_REASON_WRONG_NAME) ==
           SUCS_SUVMP_ERR_INVALID_ARG);

    /* Buffer too small returns 0 safely */
    char tiny[4];
    assert(sucs_suvmp_get_name_copy(&reg, v5, 0x00130002u, tiny, sizeof(tiny)) == 0u);

    printf("[PASS] test_custom_registry_version_evolution_and_guards\n");
}

int main(void) {
    printf("--- Running SUCS SUVMP (Versioned Mutability Policy) Tests ---\n");
    test_policy_identity_and_versions();
    test_ucd18_raw_vs_suvmp_0_1_0();
    test_custom_registry_version_evolution_and_guards();
    printf("--- ALL SUVMP TESTS PASSED ---\n");
    return 0;
}
