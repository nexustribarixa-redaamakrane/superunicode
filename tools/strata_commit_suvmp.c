/* strata_commit_suvmp.c - Record all SUVMP 0.1.0 mutations as STRATA history.
 *
 * Bootstraps a STRATA repository at the 0.1.0 baseline. Codepoints still in
 * the effective UCD name table (renamed ones) resolve as ACTIVE through
 * include_ucd_baseline and can be directly RENAMED/DELETEd/MERGEd.
 * Codepoints removed by SUVMP (deleted, merged-away) resolve as UNALLOCATED
 * and must be ALLOCATEd first with their raw UCD name, then mutated.
 *
 * Build:
 *   gcc -std=c99 -Wall -Wextra -I include -I superunicode/include \
 *       tools/strata_commit_suvmp.c src/strata/strata.c \
 *       src/strata/strata_persist.c superunicode/src/sucs_mutability.c \
 *       superunicode/src/sucs_ucd_names.c -o strata_commit_suvmp
 */

#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <stdbool.h>
#include "strata/strata.h"

#define V010 SUCS_VERSION_0_1_0

static strata_revision_t   s_revs[64];
static strata_change_t     s_changes[1024];
static char                s_pool[131072];
static strata_change_t     s_staged[1024];
static strata_branch_t     s_branches[8];
static strata_tag_t        s_tags[8];
static sucs_suvmp_rule_t   s_scratch[512];

static void stage_change(strata_repo_t *r,
                         sucs_suvmp_action_t action,
                         sucs_suvmp_reason_t  reason,
                         sucs_char_t src, sucs_char_t dst,
                         const char *name) {
    strata_change_t c;
    memset(&c, 0, sizeof(c));
    c.action      = action;
    c.reason      = reason;
    c.source_cp   = src;
    c.target_cp   = dst;
    c.name        = name;
    c.name_length = name ? (uint16_t)strlen(name) : 0u;
    int rc = strata_stage(r, &c);
    if (rc != STRATA_OK) {
        fprintf(stderr, "strata_stage failed: %d for cp=0x%X action=%d name=%s\n",
                rc, (unsigned)src, (int)action, name ? name : "(null)");
    }
    assert(rc == STRATA_OK);
}

static strata_rev_id_t do_commit(strata_repo_t *r, sucs_version_t v,
                                 uint64_t ts,
                                 const char *msg, size_t msg_len,
                                 const char *auth, size_t auth_len) {
    strata_rev_id_t id = STRATA_REV_NONE;
    int rc = strata_commit(r, v, ts, msg, (uint16_t)msg_len,
                           auth, (uint16_t)auth_len,
                           s_scratch, 512u, &id);
    if (rc != STRATA_OK) {
        fprintf(stderr, "strata_commit failed: %d\n", rc);
        int n = strata_status(r, NULL, 0u);
        fprintf(stderr, "staged remaining: %d\n", n);
    }
    assert(rc == STRATA_OK);
    return id;
}

/* All 72 RENAMEs: cp -> effective name ; reason ; origin ; raw UCD name */
typedef struct { sucs_char_t cp; const char *name; sucs_suvmp_reason_t reason; const char *origin; const char *ucd_name; } rename_t;

static const rename_t renames[] = {
/* --- UCD 18.0 NameAliases corrections (39) --- */
{ 0x01A2u, "LATIN CAPITAL LETTER GHA",               SUCS_SUVMP_REASON_WRONG_NAME,               "UCD 18.0 NameAliases", "LATIN CAPITAL LETTER OI" },
{ 0x01A3u, "LATIN SMALL LETTER GHA",                 SUCS_SUVMP_REASON_WRONG_NAME,               "UCD 18.0 NameAliases", "LATIN SMALL LETTER OI" },
{ 0x034Fu, "COMBINING GRAPHEME SEPARATOR INHIBITOR", SUCS_SUVMP_REASON_MISREPRESENTATIVE,        "SuperUnicode policy",      "COMBINING GRAPHEME JOINER" },
{ 0x0616u, "ARABIC SMALL HIGH LIGATURE ALEF WITH YEH BARREE", SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "UCD 18.0 NameAliases", "ARABIC SMALL HIGH LIGATURE ALEF WITH LAM WITH YEH" },
{ 0x0709u, "SYRIAC SUBLINEAR COLON SKEWED LEFT",     SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,        "UCD 18.0 NameAliases", "SYRIAC SUBLINEAR COLON SKEWED RIGHT" },
{ 0x0CDEu, "KANNADA LETTER LLLA",                    SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,        "UCD 18.0 NameAliases", "KANNADA LETTER FA" },
{ 0x0E9Du, "LAO LETTER FO FON",                      SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,        "UCD 18.0 NameAliases", "LAO LETTER FO TAM" },
{ 0x0E9Fu, "LAO LETTER FO SUNG",                     SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,        "UCD 18.0 NameAliases", "LAO LETTER FO FAY" },
{ 0x0EA3u, "LAO LETTER RO",                          SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,        "UCD 18.0 NameAliases", "LAO LETTER LO LING" },
{ 0x0EA5u, "LAO LETTER LO LOOT",                     SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,        "UCD 18.0 NameAliases", "LAO LETTER LO" },
{ 0x0FD0u, "TIBETAN MARK BSKA- SHOG GI MGO RGYAN",   SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,        "UCD 18.0 NameAliases", "TIBETAN MARK BKA- SHOG GI MGO RGYAN" },
{ 0x11ECu, "HANGUL JONGSEONG IEUNG-KIYEOK",          SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,        "UCD 18.0 NameAliases", "HANGUL JONGSEONG YESIEUNG-KIYEOK" },
{ 0x11EDu, "HANGUL JONGSEONG IEUNG-SSANGKIYEOK",     SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,        "UCD 18.0 NameAliases", "HANGUL JONGSEONG YESIEUNG-SSANGKIYEOK" },
{ 0x11EEu, "HANGUL JONGSEONG SSANGIEUNG",            SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,        "UCD 18.0 NameAliases", "HANGUL JONGSEONG SSANGYESIEUNG" },
{ 0x11EFu, "HANGUL JONGSEONG IEUNG-KHIEUKH",         SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,        "UCD 18.0 NameAliases", "HANGUL JONGSEONG YESIEUNG-KHIEUKH" },
{ 0x1BBDu, "SUNDANESE LETTER BHA",                   SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,        "UCD 18.0 NameAliases", "SUNDANESE LETTER ARCHAIC I" },
{ 0x2118u, "WEIERSTRASS ELLIPTIC FUNCTION",          SUCS_SUVMP_REASON_MISREPRESENTATIVE,            "UCD 18.0 NameAliases", "SCRIPT CAPITAL P" },
{ 0x2448u, "MICR ON US SYMBOL",                      SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,            "UCD 18.0 NameAliases", "OCR DASH" },
{ 0x2449u, "MICR DASH SYMBOL",                       SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,            "UCD 18.0 NameAliases", "OCR CUSTOMER ACCOUNT NUMBER" },
{ 0x2B7Au, "LEFTWARDS TRIANGLE-HEADED ARROW WITH DOUBLE VERTICAL STROKE", SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "UCD 18.0 NameAliases", "LEFTWARDS TRIANGLE-HEADED ARROW WITH DOUBLE HORIZONTAL STROKE" },
{ 0x2B7Cu, "RIGHTWARDS TRIANGLE-HEADED ARROW WITH DOUBLE VERTICAL STROKE", SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "UCD 18.0 NameAliases", "RIGHTWARDS TRIANGLE-HEADED ARROW WITH DOUBLE HORIZONTAL STROKE" },
{ 0xA015u, "YI SYLLABLE ITERATION MARK",             SUCS_SUVMP_REASON_MISREPRESENTATIVE,            "UCD 18.0 NameAliases", "YI SYLLABLE WU" },
{ 0xAA6Eu, "MYANMAR LETTER KHAMTI HHA",              SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,            "UCD 18.0 NameAliases", "MYANMAR LETTER KHAMTI LLA" },
{ 0xFE18u, "PRESENTATION FORM FOR VERTICAL RIGHT WHITE LENTICULAR BRACKET", SUCS_SUVMP_REASON_WRONG_NAME, "UCD 18.0 NameAliases", "PRESENTATION FORM FOR VERTICAL RIGHT WHITE LENTICULAR BRAKCET" },
{ 0xFEFFu, "BYTE ORDER MARK",                        SUCS_SUVMP_REASON_MISREPRESENTATIVE,                "SuperUnicode policy",      "ZERO WIDTH NO-BREAK SPACE" },
{ 0x122D4u, "CUNEIFORM SIGN NU11 TENU",             SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,            "UCD 18.0 NameAliases", "CUNEIFORM SIGN SHIR TENU" },
{ 0x122D5u, "CUNEIFORM SIGN SHIR OVER SHIR BUR OVER BUR", SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "UCD 18.0 NameAliases", "CUNEIFORM SIGN NU11 OVER NU11 BUR OVER BUR" },
{ 0x12327u, "CUNEIFORM SIGN KALAM",                 SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,            "UCD 18.0 NameAliases", "CUNEIFORM SIGN UN GUNU" },
{ 0x1680Bu, "BAMUM LETTER PHASE-A MAEMBGBIEE",      SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,            "UCD 18.0 NameAliases", "BAMUM LETTER PHASE-A MAEMGBIEE" },
{ 0x16881u, "BAMUM LETTER PHASE-B PUNGAAM",         SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,            "UCD 18.0 NameAliases", "BAMUM LETTER PHASE-B PUNGGAAM" },
{ 0x1688Eu, "BAMUM LETTER PHASE-B NGOM",            SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,            "UCD 18.0 NameAliases", "BAMUM LETTER PHASE-B NGGOM" },
{ 0x168DCu, "BAMUM LETTER PHASE-C SETFON",          SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,            "UCD 18.0 NameAliases", "BAMUM LETTER PHASE-C SHETFON" },
{ 0x1697Du, "BAMUM LETTER PHASE-E NGOP",            SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,            "UCD 18.0 NameAliases", "BAMUM LETTER PHASE-E NGGOP" },
{ 0x16E56u, "MEDEFAIDRIN CAPITAL LETTER HP",        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,            "UCD 18.0 NameAliases", "MEDEFAIDRIN CAPITAL LETTER H" },
{ 0x16E57u, "MEDEFAIDRIN CAPITAL LETTER NY",        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,            "UCD 18.0 NameAliases", "MEDEFAIDRIN CAPITAL LETTER NG" },
{ 0x16E76u, "MEDEFAIDRIN SMALL LETTER HP",          SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,            "UCD 18.0 NameAliases", "MEDEFAIDRIN SMALL LETTER H" },
{ 0x16E77u, "MEDEFAIDRIN SMALL LETTER NY",          SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,            "UCD 18.0 NameAliases", "MEDEFAIDRIN SMALL LETTER NG" },
{ 0x1B001u, "HENTAIGANA LETTER ARCHAIC YE",         SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,            "UCD 18.0 NameAliases", "HIRAGANA LETTER E-1" },
{ 0x1D0C5u, "BYZANTINE MUSICAL SYMBOL FTHORA SKLIRON CHROMA VASIS", SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "UCD 18.0 NameAliases", "BYZANTINE MUSICAL SYMBOL FHTORA SKLIRON CHROMA VASIS" },
{ 0x1E899u, "MENDE KIKAKUI SYLLABLE M172 MBOO",     SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,            "UCD 18.0 NameAliases", "MENDE KIKAKUI SYLLABLE M172 MBO" },
{ 0x1E89Au, "MENDE KIKAKUI SYLLABLE M174 MBO",      SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,            "UCD 18.0 NameAliases", "MENDE KIKAKUI SYLLABLE M174 MBOO" },

/* --- New CONFIRMED anomaly renames from review register (31) --- */
{ 0x0238u, "LATIN SMALL LETTER DB LIGATURE",         SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "LATIN SMALL LETTER DB DIGRAPH" },
{ 0x0239u, "LATIN SMALL LETTER QP LIGATURE",         SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "LATIN SMALL LETTER QP DIGRAPH" },
{ 0x025Bu, "LATIN SMALL LETTER EPSILON",             SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "LATIN SMALL LETTER OPEN E" },
{ 0x025Eu, "LATIN SMALL LETTER CLOSED REVERSED EPSILON", SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "LATIN SMALL LETTER CLOSED REVERSED OPEN E" },
{ 0x04A5u, "CYRILLIC SMALL EN GHE",                  SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "CYRILLIC SMALL LIGATURE EN GHE" },
{ 0x04B5u, "CYRILLIC SMALL TE TSE",                  SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "CYRILLIC SMALL LIGATURE TE TSE" },
{ 0x04D5u, "CYRILLIC SMALL A IE",                    SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "CYRILLIC SMALL LIGATURE A IE" },
{ 0x0A01u, "GURMUKHI SIGN ADDAK BINDI",              SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "GURMUKHI SIGN ADAK BINDI" },
{ 0x0B83u, "TAMIL SIGN AAYTHAM",                     SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "TAMIL SIGN VISARGA" },
{ 0x156Fu, "CANADIAN SYLLABICS ASTERISK",            SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "CANADIAN SYLLABICS TTH" },
{ 0x178Eu, "KHMER LETTER NNA",                       SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "KHMER LETTER NNO" },
{ 0x179Eu, "KHMER LETTER SSA",                       SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "KHMER LETTER SSO" },
{ 0x2629u, "CROSS POTENT",                           SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "CROSS OF JERUSALEM" },
{ 0x3021u, "SUZHOU NUMERAL ONE",                     SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "HANGZHOU NUMERAL ONE" },
{ 0x3022u, "SUZHOU NUMERAL TWO",                     SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "HANGZHOU NUMERAL TWO" },
{ 0x3023u, "SUZHOU NUMERAL THREE",                   SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "HANGZHOU NUMERAL THREE" },
{ 0x3024u, "SUZHOU NUMERAL FOUR",                    SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "HANGZHOU NUMERAL FOUR" },
{ 0x3025u, "SUZHOU NUMERAL FIVE",                    SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "HANGZHOU NUMERAL FIVE" },
{ 0x3026u, "SUZHOU NUMERAL SIX",                     SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "HANGZHOU NUMERAL SIX" },
{ 0x3027u, "SUZHOU NUMERAL SEVEN",                   SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "HANGZHOU NUMERAL SEVEN" },
{ 0x3028u, "SUZHOU NUMERAL EIGHT",                   SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "HANGZHOU NUMERAL EIGHT" },
{ 0x3029u, "SUZHOU NUMERAL NINE",                    SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "HANGZHOU NUMERAL NINE" },
{ 0x3038u, "SUZHOU NUMERAL TEN",                     SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "HANGZHOU NUMERAL TEN" },
{ 0x3039u, "SUZHOU NUMERAL TWENTY",                  SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "HANGZHOU NUMERAL TWENTY" },
{ 0x303Au, "SUZHOU NUMERAL THIRTY",                  SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "HANGZHOU NUMERAL THIRTY" },
{ 0x1D300u, "MONOGRAM FOR HUMAN",                   SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "MONOGRAM FOR EARTH" },
{ 0x1D301u, "DIGRAM FOR HEAVENLY HUMAN",            SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "DIGRAM FOR HEAVENLY EARTH" },
{ 0x1D302u, "DIGRAM FOR EARTHLY HUMAN",             SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "DIGRAM FOR HUMAN EARTH" },
{ 0x1D303u, "DIGRAM FOR HUMANLY HEAVEN",            SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "DIGRAM FOR EARTHLY HEAVEN" },
{ 0x1D304u, "DIGRAM FOR HUMANLY EARTH",             SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "DIGRAM FOR EARTHLY HUMAN" },
{ 0x1D305u, "DIGRAM FOR HUMANLY HUMAN",             SUCS_SUVMP_REASON_HISTORICAL_CORRECTION, "SuperUnicode anomaly review", "DIGRAM FOR EARTH" },
};

static const size_t n_renames = sizeof(renames) / sizeof(renames[0]);

/* All 13 DELETEs: source ; reason ; raw UCD name */
typedef struct { sucs_char_t cp; sucs_suvmp_reason_t reason; const char *ucd_name; } delete_t;

static const delete_t deletions[] = {
{ 0x0149u, SUCS_SUVMP_REASON_DEPRECATED, "LATIN SMALL LETTER N PRECEDED BY APOSTROPHE" },
{ 0x0673u, SUCS_SUVMP_REASON_DEPRECATED, "ARABIC LETTER ALEF WITH WAVY HAMZA BELOW" },
{ 0x0F77u, SUCS_SUVMP_REASON_DEPRECATED, "TIBETAN VOWEL SIGN VOCALIC RR" },
{ 0x0F79u, SUCS_SUVMP_REASON_DEPRECATED, "TIBETAN VOWEL SIGN VOCALIC LL" },
{ 0x17A3u, SUCS_SUVMP_REASON_DEPRECATED, "KHMER INDEPENDENT VOWEL QAQ" },
{ 0x17A4u, SUCS_SUVMP_REASON_DEPRECATED, "KHMER INDEPENDENT VOWEL QAA" },
{ 0x206Au, SUCS_SUVMP_REASON_DEPRECATED, "INHIBIT SYMMETRIC SWAPPING" },
{ 0x206Bu, SUCS_SUVMP_REASON_DEPRECATED, "ACTIVATE SYMMETRIC SWAPPING" },
{ 0x206Cu, SUCS_SUVMP_REASON_DEPRECATED, "INHIBIT ARABIC FORM SHAPING" },
{ 0x206Du, SUCS_SUVMP_REASON_DEPRECATED, "ACTIVATE ARABIC FORM SHAPING" },
{ 0x206Eu, SUCS_SUVMP_REASON_DEPRECATED, "NATIONAL DIGIT SHAPES" },
{ 0x206Fu, SUCS_SUVMP_REASON_DEPRECATED, "NOMINAL DIGIT SHAPES" },
{ 0xE0001u, SUCS_SUVMP_REASON_DEPRECATED, "LANGUAGE TAG" },
};
static const size_t n_deletions = sizeof(deletions) / sizeof(deletions[0]);

/* All 5 MERGEs: source -> target ; raw UCD names */
typedef struct { sucs_char_t src; sucs_char_t dst; const char *src_name; const char *dst_name; } merge_t;

static const merge_t merges[] = {
{ 0x2126u, 0x03A9u, "OHM SIGN", "GREEK CAPITAL LETTER OMEGA" },
{ 0x212Au, 0x004Bu, "KELVIN SIGN", "LATIN CAPITAL LETTER K" },
{ 0x212Bu, 0x00C5u, "ANGSTROM SIGN", "LATIN CAPITAL LETTER A WITH RING ABOVE" },
{ 0x2329u, 0x3008u, "LEFT-POINTING ANGLE BRACKET", "LEFT ANGLE BRACKET" },
{ 0x232Au, 0x3009u, "RIGHT-POINTING ANGLE BRACKET", "RIGHT ANGLE BRACKET" },
};
static const size_t n_merges = sizeof(merges) / sizeof(merges[0]);

int main(void) {
    strata_repo_t r;

    printf("=== STRATA: committing SUVMP 0.1.0 mutations as history ===\n\n");

    /* 1. Initialize repository */
    assert(strata_repo_init(&r, s_revs, 64, s_changes, 1024,
                            s_pool, 131072, s_staged, 1024,
                            s_branches, 8, s_tags, 8)
           == STRATA_OK);

    /* 2. Create the 0.1.0 baseline. UCD codepoints in the effective name
     *    table resolve as ACTIVE through include_ucd_baseline. Codepoints
     *    removed by SUVMP (deleted, merged-away) resolve as UNALLOCATED and
     *    need explicit ALLOCATE first. */
    strata_rev_id_t base;
    assert(strata_create_baseline(&r, 1000u,
                                  "SUVMP 0.1.0 baseline",
                                  21u,
                                  "superunicode", 13u,
                                  &base) == STRATA_OK);
    printf("baseline: rev=%llu\n", (unsigned long long)base);

    /* 3. Stage RENAME changes (codepoints are ACTIVE through UCD baseline) */
    for (size_t i = 0u; i < n_renames; i++) {
        const rename_t *rn = &renames[i];
        stage_change(&r, SUCS_SUVMP_ACTION_RENAME, rn->reason,
                     rn->cp, rn->cp, rn->name);
    }
    printf("staged %zu renames\n", n_renames);

    /* 4. ALLOCATE then DELETE deleted codepoints (removed from effective
     *    UCD table, so they resolve as UNALLOCATED through baseline) */
    for (size_t i = 0u; i < n_deletions; i++) {
        const delete_t *d = &deletions[i];
        stage_change(&r, SUCS_SUVMP_ACTION_ALLOCATE,
                     SUCS_SUVMP_REASON_VERSIONED_ALLOC,
                     d->cp, d->cp, d->ucd_name);
        stage_change(&r, SUCS_SUVMP_ACTION_DELETE, d->reason,
                     d->cp, d->cp, d->ucd_name);
    }
    printf("staged %zu delete pairs (allocate+delete)\n", n_deletions);

    /* 5. ALLOCATE merge sources (removed from effective UCD table) then MERGE
     *    Merge targets (e.g. U+00C5) are still in effective table, so no
     *    allocate needed for them. */
    for (size_t i = 0u; i < n_merges; i++) {
        const merge_t *m = &merges[i];
        stage_change(&r, SUCS_SUVMP_ACTION_ALLOCATE,
                     SUCS_SUVMP_REASON_VERSIONED_ALLOC,
                     m->src, m->src, m->src_name);
        stage_change(&r, SUCS_SUVMP_ACTION_MERGE, SUCS_SUVMP_REASON_DUPLICATE,
                     m->src, m->dst, m->src_name);
    }
    printf("staged %zu merge pairs (allocate+merge)\n", n_merges);

    /* Verify staging count */
    int staged = strata_status(&r, NULL, 0u);
    size_t expected = n_renames + n_deletions * 2u + n_merges * 2u;
    printf("total staged: %d (expected %zu)\n", staged, expected);
    assert(staged == (int)expected);

    /* 6. Commit as a single 0.1.0 revision */
    const char *msg = "SUVMP 0.1.0: 72 renames, 13 deletions, 5 merges "
                      "(incl. U+212B ANGSTROM SIGN merged into U+00C5, "
                      "31 CONFIRMED anomaly name corrections)";
    const char *auth = "superunicode-release";
    strata_rev_id_t rev = do_commit(&r, V010, 1001u,
                                    msg, strlen(msg),
                                    auth, strlen(auth));
    printf("committed: rev=%llu at version 0.1.0\n",
           (unsigned long long)rev);

    /* 7. Tag as 0.1.0 */
    assert(strata_tag_create(&r, "0.1.0", 5u, rev) == STRATA_OK);
    printf("tagged 0.1.0 -> rev=%llu\n", (unsigned long long)rev);

    /* 8. Verify: resolve key codepoints through STRATA history */
    sucs_suvmp_resolution_t res;
    const char *name = NULL;
    uint16_t len = 0u;

    /* U+0238 should resolve to DB LIGATURE (renamed) */
    assert(strata_resolve_at(&r, rev, 0x0238u, s_scratch, 512u, &res)
           == STRATA_OK);
    assert(res.state == SUCS_SUVMP_STATE_RENAMED);
    assert(strata_name_at(&r, rev, 0x0238u, s_scratch, 512u, &name, &len)
           == STRATA_OK);
    assert(len == 30u && memcmp(name, "LATIN SMALL LETTER DB LIGATURE", 30) == 0);
    printf("U+0238 -> '%.*s' (RENAMED) ✓\n", (int)len, name);

    /* U+212B should resolve to MERGED_FROM -> U+00C5 */
    assert(strata_resolve_at(&r, rev, 0x212Bu, s_scratch, 512u, &res)
           == STRATA_OK);
    assert(res.state == SUCS_SUVMP_STATE_MERGED_FROM);
    assert(res.redirect_cp == 0x00C5u);
    printf("U+212B -> MERGED into U+00C5 ✓\n");

    /* U+00C5 (merge target) should still resolve as active/renamed_to */
    assert(strata_resolve_at(&r, rev, 0x00C5u, s_scratch, 512u, &res)
           == STRATA_OK);
    printf("U+00C5 -> state=%d ✓\n", (int)res.state);

    /* U+0149 should be DELETED */
    assert(strata_resolve_at(&r, rev, 0x0149u, s_scratch, 512u, &res)
           == STRATA_OK);
    assert(res.state == SUCS_SUVMP_STATE_DELETED);
    printf("U+0149 -> DELETED ✓\n");

    /* 9. Get history for U+212B — should show ALLOCATE then MERGE */
    strata_history_entry_t hist[8];
    size_t nh = strata_get_history(&r, 0x212Bu, hist, 8u);
    assert(nh == 2u);
    assert(hist[0].action == SUCS_SUVMP_ACTION_ALLOCATE);
    assert(hist[1].action == SUCS_SUVMP_ACTION_MERGE);
    assert(hist[1].target_cp == 0x00C5u);
    assert(hist[1].version == V010);
    printf("U+212B history: ALLOCATE then MERGE to U+00C5 ✓\n");

    /* 10. Get history for U+0238 — should show just RENAME */
    nh = strata_get_history(&r, 0x0238u, hist, 8u);
    assert(nh == 1u);
    assert(hist[0].action == SUCS_SUVMP_ACTION_RENAME);
    printf("U+0238 history: 1 RENAME at v0.1.0 ✓\n");

    /* 11. Get history for U+0149 — should show ALLOCATE then DELETE */
    nh = strata_get_history(&r, 0x0149u, hist, 8u);
    assert(nh == 2u);
    assert(hist[0].action == SUCS_SUVMP_ACTION_ALLOCATE);
    assert(hist[1].action == SUCS_SUVMP_ACTION_DELETE);
    printf("U+0149 history: ALLOCATE then DELETE ✓\n");

    /* 12. Diff baseline -> rev should show all changed codepoints */
    strata_diff_entry_t diffs[256];
    int nd = strata_diff(&r, base, rev, s_scratch, 512u, diffs, 256u);
    assert(nd >= 0);
    printf("diff baseline->0.1.0: %d changed codepoints ✓\n", nd);

    /* 13. Log should show 2 revisions */
    {
        strata_rev_id_t log[16];
        size_t nl = strata_log_ex(&r, rev, NULL, 0u, log, 16u);
        assert(nl == 2u);
        printf("log: %zu revisions ✓\n", nl);
    }

    printf("\n=== All SUVMP 0.1.0 mutations committed to STRATA history ===\n");
    return 0;
}
