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

void test_merges_markers_and_history(void) {
    sucs_suvmp_resolution_t res;
    sucs_suvmp_history_entry_t hist[8];

    /* New reasons/actions/states have stable names. */
    assert(strcmp(sucs_suvmp_reason_name(SUCS_SUVMP_REASON_DUPLICATE), "DUPLICATE") == 0);
    assert(strcmp(sucs_suvmp_reason_name(SUCS_SUVMP_REASON_HISTORICAL_CORRECTION),
                  "HISTORICAL_CORRECTION") == 0);
    assert(strcmp(sucs_suvmp_reason_name(SUCS_SUVMP_REASON_REPLACEMENT), "REPLACEMENT") == 0);
    assert(strcmp(sucs_suvmp_action_name(SUCS_SUVMP_ACTION_MERGE), "MERGE") == 0);
    assert(strcmp(sucs_suvmp_state_name(SUCS_SUVMP_STATE_MERGED_FROM), "MERGED_FROM") == 0);

    /* Canonical duplicates are merged into their letters (U18 data). */
    assert(sucs_suvmp_resolve(NULL, SUCS_VERSION_0_1_0, 0x2126u, &res) == false);
    assert(res.state == SUCS_SUVMP_STATE_MERGED_FROM);
    assert(res.reason == SUCS_SUVMP_REASON_DUPLICATE);
    assert(res.redirect_cp == 0x03A9u);
    assert(sucs_suvmp_follow_merge(NULL, SUCS_VERSION_0_1_0, 0x2126u) == 0x03A9u);
    assert(sucs_suvmp_follow_merge(NULL, SUCS_VERSION_0_1_0, 0x212Au) == 0x004Bu);
    assert(sucs_suvmp_follow_merge(NULL, SUCS_VERSION_0_1_0, 0x2329u) == 0x3008u);
    assert(sucs_suvmp_is_allocated(NULL, SUCS_VERSION_0_1_0, 0x03A9u) == true);

    /* Remaining U18 Deprecated-property codepoints are deleted. */
    assert(sucs_suvmp_is_allocated(NULL, SUCS_VERSION_0_1_0, 0x0F77u) == false);
    assert(sucs_suvmp_resolve(NULL, SUCS_VERSION_0_1_0, 0x17A4u, &res) == false);
    assert(res.state == SUCS_SUVMP_STATE_DELETED);

    /* Historical-correction rename is effective. */
    assert_suvmp_name(NULL, SUCS_VERSION_0_1_0, 0x0616u,
                      "ARABIC SMALL HIGH LIGATURE ALEF WITH YEH BARREE");

    /* SUVMP marker allocations. */
    assert_suvmp_name(NULL, SUCS_VERSION_0_1_0, 0x00120002u, "SUCS DEPRECATED CHARACTER MARKER");
    assert_suvmp_name(NULL, SUCS_VERSION_0_1_0, 0x00120003u, "SUCS RELOCATION MARKER");
    assert_suvmp_name(NULL, SUCS_VERSION_0_1_0, 0x00120004u, "SUCS MUTABILITY MARKER");
    assert_suvmp_name(NULL, SUCS_VERSION_0_1_0, 0x00120005u, "SUCS LEGACY NAME MARKER");
    assert_suvmp_name(NULL, SUCS_VERSION_0_1_0, 0x00120006u, "SUCS VERSION BOUNDARY MARKER");
    assert_suvmp_name(NULL, SUCS_VERSION_0_1_0, 0x00120007u, "SUCS CHARACTER REVISION MARKER");

    /* Builtin history for a merged codepoint: exactly the merge rule. */
    assert(sucs_suvmp_get_history(NULL, 0x2126u, hist, 8) == 1u);
    assert(hist[0].action == SUCS_SUVMP_ACTION_MERGE);
    assert(hist[0].target_cp == 0x03A9u);
    assert(hist[0].version == SUCS_VERSION_0_1_0);
    assert(sucs_suvmp_get_history(NULL, 0x2126u, NULL, 0u) == 1u);

    /* Version-aware history on a custom registry (the U+2118 example):
     * allocate at 0.1.0, rename at 0.2.0, rename again at 0.3.0.
     * 0.1.0 is the first legitimate SuperUnicode version. */
    {
        sucs_suvmp_rule_t buf[8];
        sucs_suvmp_registry_t reg;
        sucs_version_t v00 = SUCS_VERSION_PACK(0u, 1u, 0u);
        sucs_version_t v01 = SUCS_VERSION_PACK(0u, 2u, 0u);
        sucs_version_t v02 = SUCS_VERSION_PACK(0u, 3u, 0u);
        assert(sucs_suvmp_registry_init(&reg, buf, 8u, false) == SUCS_SUVMP_OK);
        assert(sucs_suvmp_allocate(&reg, v00, 0x2118u, "SCRIPT CAPITAL P") == SUCS_SUVMP_OK);
        assert(sucs_suvmp_rename(&reg, v01, 0x2118u, "WEIERSTRASS ELLIPTIC FUNCTION",
                                  SUCS_SUVMP_REASON_MISREPRESENTATIVE) == SUCS_SUVMP_OK);
        assert(sucs_suvmp_rename(&reg, v02, 0x2118u, "WEIERSTRASS ELLIPTIC FUNCTION SYMBOL",
                                  SUCS_SUVMP_REASON_CLARIFICATION) == SUCS_SUVMP_OK);
        assert(sucs_suvmp_merge(&reg, v02, 0x2118u, 0x2118u,
                                 SUCS_SUVMP_REASON_DUPLICATE) == SUCS_SUVMP_ERR_INVALID_ARG);
        assert(sucs_suvmp_get_history(&reg, 0x2118u, hist, 8) == 3u);
        assert(hist[0].version == v00 && hist[0].action == SUCS_SUVMP_ACTION_ALLOCATE);
        assert(strcmp(hist[0].name, "SCRIPT CAPITAL P") == 0);
        assert(hist[1].version == v01 && hist[1].action == SUCS_SUVMP_ACTION_RENAME);
        assert(strcmp(hist[1].name, "WEIERSTRASS ELLIPTIC FUNCTION") == 0);
        assert(hist[2].version == v02);
        assert(strcmp(hist[2].name, "WEIERSTRASS ELLIPTIC FUNCTION SYMBOL") == 0);
        assert_suvmp_name(&reg, v00, 0x2118u, "SCRIPT CAPITAL P");
        assert_suvmp_name(&reg, v01, 0x2118u, "WEIERSTRASS ELLIPTIC FUNCTION");
        assert_suvmp_name(&reg, v02, 0x2118u, "WEIERSTRASS ELLIPTIC FUNCTION SYMBOL");
        /* 0.0.0 and out-of-range packed versions are never valid. */
        {
            sucs_suvmp_resolution_t inv;
            sucs_version_t bad = SUCS_VERSION_PACK(0u, 0u, 0u);
            assert(sucs_suvmp_allocate(&reg, bad, 0x00130099u, "BAD") ==
                   SUCS_SUVMP_ERR_INVALID_ARG);
            assert(sucs_suvmp_allocate(&reg, 0x01000000u, 0x00130099u, "BAD") ==
                   SUCS_SUVMP_ERR_INVALID_ARG);
            assert(sucs_suvmp_resolve(&reg, bad, 0x2118u, &inv) == false);
            assert(inv.state == SUCS_SUVMP_STATE_UNALLOCATED &&
                   inv.queried_version == bad && inv.name == NULL);
            assert(sucs_suvmp_get_name(&reg, bad, 0x2118u, NULL) == NULL);
            assert(sucs_suvmp_follow_relocation(&reg, bad, 0x2118u) ==
                   SUCS_INVALID_CODEPOINT);
            assert(reg.count == 3u);
        }
    }

    printf("[PASS] test_merges_markers_and_history\n");
}

/* Golden parity with Public/0.1.0/sucd/SUVMutations.txt: every compiled
 * record resolves exactly as the manifest states, and the built-in registry
 * contains exactly the locked 0.1.0 counts (41/13/1/4 Unicode-derived rules
 * plus 8 native ALLOCATE rules). */
void test_manifest_rule_counts(void) {
    static const struct {
        sucs_char_t cp;
        const char *name;
    } renames[] = {
        { 0x000001A2u, "LATIN CAPITAL LETTER GHA" },
        { 0x000001A3u, "LATIN SMALL LETTER GHA" },
        { 0x0000034Fu, "COMBINING GRAPHEME SEPARATOR INHIBITOR" },
        { 0x00000616u, "ARABIC SMALL HIGH LIGATURE ALEF WITH YEH BARREE" },
        { 0x00000709u, "SYRIAC SUBLINEAR COLON SKEWED LEFT" },
        { 0x00000CDEu, "KANNADA LETTER LLLA" },
        { 0x00000E9Du, "LAO LETTER FO FON" },
        { 0x00000E9Fu, "LAO LETTER FO FAY" },
        { 0x00000EA3u, "LAO LETTER RO" },
        { 0x00000EA5u, "LAO LETTER LO" },
        { 0x00000FD0u, "TIBETAN MARK BKA- SHOG GI MGO RGYAN" },
        { 0x000011ECu, "HANGUL JONGSEONG YESIEUNG-KIYEOK" },
        { 0x000011EDu, "HANGUL JONGSEONG YESIEUNG-SSANGKIYEOK" },
        { 0x000011EEu, "HANGUL JONGSEONG SSANGYESIEUNG" },
        { 0x000011EFu, "HANGUL JONGSEONG YESIEUNG-KHIEUKH" },
        { 0x00001BBDu, "SUNDANESE LETTER ARCHAIC I" },
        { 0x00002118u, "WEIERSTRASS ELLIPTIC FUNCTION" },
        { 0x00002448u, "MICR ON US SYMBOL" },
        { 0x00002449u, "MICR DASH SYMBOL" },
        { 0x00002B7Au, "LEFTWARDS TRIANGLE-HEADED ARROW WITH DOUBLE VERTICAL STROKE" },
        { 0x00002B7Cu, "RIGHTWARDS TRIANGLE-HEADED ARROW WITH DOUBLE VERTICAL STROKE" },
        { 0x0000A015u, "YI SYLLABLE ITERATION MARK" },
        { 0x0000AA6Eu, "MYANMAR LETTER KHAMTI LLA" },
        { 0x0000FE18u, "PRESENTATION FORM FOR VERTICAL RIGHT WHITE LENTICULAR BRACKET" },
        { 0x0000FEFFu, "BYTE ORDER MARK" },
        { 0x000122D4u, "CUNEIFORM SIGN NU11 TENU" },
        { 0x000122D5u, "CUNEIFORM SIGN NU11 OVER NU11 BUR OVER BUR" },
        { 0x00012327u, "CUNEIFORM SIGN KALAM" },
        { 0x0001680Bu, "BAMUM LETTER PHASE-A MAEMGBIEE" },
        { 0x00016881u, "BAMUM LETTER PHASE-B PUNGGAAM" },
        { 0x0001688Eu, "BAMUM LETTER PHASE-B NGGOM" },
        { 0x000168DCu, "BAMUM LETTER PHASE-C SHETFON" },
        { 0x0001697Du, "BAMUM LETTER PHASE-E NGGOP" },
        { 0x00016E56u, "MEDEFAIDRIN CAPITAL LETTER H" },
        { 0x00016E57u, "MEDEFAIDRIN CAPITAL LETTER NG" },
        { 0x00016E76u, "MEDEFAIDRIN SMALL LETTER H" },
        { 0x00016E77u, "MEDEFAIDRIN SMALL LETTER NG" },
        { 0x0001B001u, "HENTAIGANA LETTER E-1" },
        { 0x0001D0C5u, "BYZANTINE MUSICAL SYMBOL FTHORA SKLIRON CHROMA VASIS" },
        { 0x0001E899u, "MENDE KIKAKUI SYLLABLE M172 MBO" },
        { 0x0001E89Au, "MENDE KIKAKUI SYLLABLE M174 MBOO" },
    };
    static const sucs_char_t deletions[] = {
        0x0149u, 0x0673u, 0x0F77u, 0x0F79u, 0x17A3u, 0x17A4u,
        0x206Au, 0x206Bu, 0x206Cu, 0x206Du, 0x206Eu, 0x206Fu, 0xE0001u
    };
    static const struct {
        sucs_char_t source;
        sucs_char_t target;
    } merges[] = {
        { 0x2126u, 0x03A9u },
        { 0x212Au, 0x004Bu },
        { 0x2329u, 0x3008u },
        { 0x232Au, 0x3009u },
    };

    sucs_suvmp_resolution_t res;
    size_t counts[5] = { 0u, 0u, 0u, 0u, 0u };

    assert(sizeof(renames) / sizeof(renames[0]) == 41u);
    assert(sizeof(deletions) / sizeof(deletions[0]) == 13u);
    assert(sizeof(merges) / sizeof(merges[0]) == 4u);

    for (size_t i = 0u; i < sizeof(renames) / sizeof(renames[0]); i++) {
        assert_suvmp_name(NULL, SUCS_VERSION_0_1_0, renames[i].cp, renames[i].name);
    }
    for (size_t i = 0u; i < sizeof(deletions) / sizeof(deletions[0]); i++) {
        assert(sucs_suvmp_resolve(NULL, SUCS_VERSION_0_1_0, deletions[i], &res) == false);
        assert(res.state == SUCS_SUVMP_STATE_DELETED);
        assert(res.reason == SUCS_SUVMP_REASON_DEPRECATED);
    }
    for (size_t i = 0u; i < sizeof(merges) / sizeof(merges[0]); i++) {
        assert(sucs_suvmp_resolve(NULL, SUCS_VERSION_0_1_0, merges[i].source, &res) == false);
        assert(res.state == SUCS_SUVMP_STATE_MERGED_FROM);
        assert(res.redirect_cp == merges[i].target);
        assert(sucs_suvmp_follow_merge(NULL, SUCS_VERSION_0_1_0, merges[i].source) ==
               merges[i].target);
    }
    assert(sucs_suvmp_resolve(NULL, SUCS_VERSION_0_1_0, 0x212Bu, &res) == false);
    assert(res.state == SUCS_SUVMP_STATE_RELOCATED_FROM);
    assert(res.redirect_cp == 0x00120020u);

    /* Exact registry composition. Each rule is counted once at its source. */
    for (sucs_char_t cp = 0u; cp <= 0x00120008u; cp++) {
        sucs_suvmp_history_entry_t history[4];
        size_t total = sucs_suvmp_get_history(NULL, cp, history, 4u);
        for (size_t i = 0u; i < total && i < 4u; i++) {
            if (history[i].source_cp == cp) {
                counts[history[i].action]++;
            }
        }
    }
    assert(counts[SUCS_SUVMP_ACTION_RENAME] == 41u);
    assert(counts[SUCS_SUVMP_ACTION_DELETE] == 13u);
    assert(counts[SUCS_SUVMP_ACTION_RELOCATE] == 1u);
    assert(counts[SUCS_SUVMP_ACTION_MERGE] == 4u);
    assert(counts[SUCS_SUVMP_ACTION_ALLOCATE] == 8u);

    printf("[PASS] test_manifest_rule_counts\n");
}

int main(void) {
    printf("--- Running SUCS SUVMP (Versioned Mutability Policy) Tests ---\n");
    test_policy_identity_and_versions();
    test_ucd18_raw_vs_suvmp_0_1_0();
    test_custom_registry_version_evolution_and_guards();
    test_merges_markers_and_history();
    test_manifest_rule_counts();
    printf("--- ALL SUVMP TESTS PASSED ---\n");
    return 0;
}
