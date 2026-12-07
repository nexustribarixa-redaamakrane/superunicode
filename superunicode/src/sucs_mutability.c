#include "superunicode/sucs_mutability.h"

/* ========================================================================
 * Built-in SuperUnicode Versioned Mutability Policy (SUVMP) Ruleset
 *
 * - Version 0.1.0 (SUCS_VERSION_CURRENT): applies SuperUnicode's initial
 *   SUVMP rectifications over the Unicode 18.0 UCD baseline — renaming
 *   wrong/misrepresentative names, deleting deprecated codepoints,
 *   relocating misplaced duplicates, and registering version-controlled
 *   native SUCS allocations.
 *
 * The generated UCD name database (sucs_ucd_names.c) already carries the
 * 0.1.0 rectifications baked in at generation time, so the baseline lookup
 * returns effective names and no entry for deleted/relocated-away
 * codepoints. These rules remain the versioned record of each change (and
 * the only source of the native allocations); relocation handling below
 * therefore still honours a named RELOCATE rule whose source is already
 * absent from the effective baseline.
 *
 * Future releases (e.g., 0.2.0) append or update versioned rules here;
 * no codepoint, name, or allocation is permanently frozen.
 * ======================================================================== */

static sucs_suvmp_rule_t sucs_suvmp_default_rules[] = {
    /* ── 0.1.0: Renames for wrong or misrepresentative names ───────── */
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_WRONG_NAME,
        0x0000FE18u,
        0x0000FE18u,
        "PRESENTATION FORM FOR VERTICAL RIGHT WHITE LENTICULAR BRACKET"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_MISREPRESENTATIVE,
        0x00002118u,
        0x00002118u,
        "WEIERSTRASS ELLIPTIC FUNCTION"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_MISREPRESENTATIVE,
        0x0000034Fu,
        0x0000034Fu,
        "COMBINING GRAPHEME SEPARATOR INHIBITOR"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_WRONG_NAME,
        0x000001A2u,
        0x000001A2u,
        "LATIN CAPITAL LETTER GHA"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_WRONG_NAME,
        0x000001A3u,
        0x000001A3u,
        "LATIN SMALL LETTER GHA"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_MISREPRESENTATIVE,
        0x0000A015u,
        0x0000A015u,
        "YI SYLLABLE ITERATION MARK"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_MISREPRESENTATIVE,
        0x0000FEFFu,
        0x0000FEFFu,
        "BYTE ORDER MARK"
    },

    /* ── 0.1.0: Deletions of deprecated characters ─────────────────── */
    { SUCS_VERSION_0_1_0, SUCS_SUVMP_ACTION_DELETE, SUCS_SUVMP_REASON_DEPRECATED, 0x00000149u, 0x00000149u, NULL },
    { SUCS_VERSION_0_1_0, SUCS_SUVMP_ACTION_DELETE, SUCS_SUVMP_REASON_DEPRECATED, 0x00000673u, 0x00000673u, NULL },
    { SUCS_VERSION_0_1_0, SUCS_SUVMP_ACTION_DELETE, SUCS_SUVMP_REASON_DEPRECATED, 0x0000206Au, 0x0000206Au, NULL },
    { SUCS_VERSION_0_1_0, SUCS_SUVMP_ACTION_DELETE, SUCS_SUVMP_REASON_DEPRECATED, 0x0000206Bu, 0x0000206Bu, NULL },
    { SUCS_VERSION_0_1_0, SUCS_SUVMP_ACTION_DELETE, SUCS_SUVMP_REASON_DEPRECATED, 0x0000206Cu, 0x0000206Cu, NULL },
    { SUCS_VERSION_0_1_0, SUCS_SUVMP_ACTION_DELETE, SUCS_SUVMP_REASON_DEPRECATED, 0x0000206Du, 0x0000206Du, NULL },
    { SUCS_VERSION_0_1_0, SUCS_SUVMP_ACTION_DELETE, SUCS_SUVMP_REASON_DEPRECATED, 0x0000206Eu, 0x0000206Eu, NULL },
    { SUCS_VERSION_0_1_0, SUCS_SUVMP_ACTION_DELETE, SUCS_SUVMP_REASON_DEPRECATED, 0x0000206Fu, 0x0000206Fu, NULL },
    { SUCS_VERSION_0_1_0, SUCS_SUVMP_ACTION_DELETE, SUCS_SUVMP_REASON_DEPRECATED, 0x000E0001u, 0x000E0001u, NULL },
    /* Remaining Unicode 18.0 Deprecated-property codepoints (PropList.txt): */
    { SUCS_VERSION_0_1_0, SUCS_SUVMP_ACTION_DELETE, SUCS_SUVMP_REASON_DEPRECATED, 0x00000F77u, 0x00000F77u, NULL },
    { SUCS_VERSION_0_1_0, SUCS_SUVMP_ACTION_DELETE, SUCS_SUVMP_REASON_DEPRECATED, 0x00000F79u, 0x00000F79u, NULL },
    { SUCS_VERSION_0_1_0, SUCS_SUVMP_ACTION_DELETE, SUCS_SUVMP_REASON_DEPRECATED, 0x000017A3u, 0x000017A3u, NULL },
    { SUCS_VERSION_0_1_0, SUCS_SUVMP_ACTION_DELETE, SUCS_SUVMP_REASON_DEPRECATED, 0x000017A4u, 0x000017A4u, NULL },

    /* ── 0.1.0: Relocation of misplaced canonical duplicate ────────── */
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RELOCATE,
        SUCS_SUVMP_REASON_MISREPRESENTATIVE,
        0x0000212Bu,
        0x00120020u,
        "DEPRECATED ANGSTROM SIGN ARCHIVE"
    },

    /* ── 0.1.0: Merges of canonical duplicates into their letters ────── */
    /* Determined from Unicode 18.0 UnicodeData.txt: canonical singleton
     * decompositions (no <tag>) in the letterlike/bracket repertoire.
     * Compatibility (<font>/<compat>) decompositions are NOT merges. */
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_MERGE,
        SUCS_SUVMP_REASON_DUPLICATE,
        0x00002126u, /* OHM SIGN */
        0x000003A9u, /* GREEK CAPITAL LETTER OMEGA */
        NULL
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_MERGE,
        SUCS_SUVMP_REASON_DUPLICATE,
        0x0000212Au, /* KELVIN SIGN */
        0x0000004Bu, /* LATIN CAPITAL LETTER K */
        NULL
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_MERGE,
        SUCS_SUVMP_REASON_DUPLICATE,
        0x00002329u, /* LEFT-POINTING ANGLE BRACKET (deprecated) */
        0x00003008u, /* LEFT ANGLE BRACKET */
        NULL
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_MERGE,
        SUCS_SUVMP_REASON_DUPLICATE,
        0x0000232Au, /* RIGHT-POINTING ANGLE BRACKET (deprecated) */
        0x00003009u, /* RIGHT ANGLE BRACKET */
        NULL
    },

    /* ── 0.1.0: Version-controlled native SU allocations ────────────── */
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_ALLOCATE,
        SUCS_SUVMP_REASON_VERSIONED_ALLOC,
        0x00120000u,
        0x00120000u,
        "SUCS PROTOTYPE SEAL"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_ALLOCATE,
        SUCS_SUVMP_REASON_VERSIONED_ALLOC,
        0x00120001u,
        0x00120001u,
        "SUCS VERSION MARKER"
    },

    /* ── 0.1.0: SUVMP marker allocations ─────────────────────────────── */
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_ALLOCATE,
        SUCS_SUVMP_REASON_VERSIONED_ALLOC,
        0x00120002u,
        0x00120002u,
        "SUCS DEPRECATED CHARACTER MARKER"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_ALLOCATE,
        SUCS_SUVMP_REASON_VERSIONED_ALLOC,
        0x00120003u,
        0x00120003u,
        "SUCS RELOCATION MARKER"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_ALLOCATE,
        SUCS_SUVMP_REASON_VERSIONED_ALLOC,
        0x00120004u,
        0x00120004u,
        "SUCS MUTABILITY MARKER"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_ALLOCATE,
        SUCS_SUVMP_REASON_VERSIONED_ALLOC,
        0x00120005u,
        0x00120005u,
        "SUCS LEGACY NAME MARKER"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_ALLOCATE,
        SUCS_SUVMP_REASON_VERSIONED_ALLOC,
        0x00120006u,
        0x00120006u,
        "SUCS VERSION BOUNDARY MARKER"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_ALLOCATE,
        SUCS_SUVMP_REASON_VERSIONED_ALLOC,
        0x00120007u,
        0x00120007u,
        "SUCS CHARACTER REVISION MARKER"
    },

    /* ── 0.1.0: Historical-correction renames (U18 NameAliases) ─────── */
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x00000616u,
        0x00000616u,
        "ARABIC SMALL HIGH LIGATURE ALEF WITH YEH BARREE"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x00000709u,
        0x00000709u,
        "SYRIAC SUBLINEAR COLON SKEWED LEFT"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x00000CDEu,
        0x00000CDEu,
        "KANNADA LETTER LLLA"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x00000E9Du,
        0x00000E9Du,
        "LAO LETTER FO FON"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x00000E9Fu,
        0x00000E9Fu,
        "LAO LETTER FO FAY"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x00000EA3u,
        0x00000EA3u,
        "LAO LETTER RO"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x00000EA5u,
        0x00000EA5u,
        "LAO LETTER LO"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x00000FD0u,
        0x00000FD0u,
        "TIBETAN MARK BKA- SHOG GI MGO RGYAN"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x000011ECu,
        0x000011ECu,
        "HANGUL JONGSEONG YESIEUNG-KIYEOK"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x000011EDu,
        0x000011EDu,
        "HANGUL JONGSEONG YESIEUNG-SSANGKIYEOK"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x000011EEu,
        0x000011EEu,
        "HANGUL JONGSEONG SSANGYESIEUNG"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x000011EFu,
        0x000011EFu,
        "HANGUL JONGSEONG YESIEUNG-KHIEUKH"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x00001BBDu,
        0x00001BBDu,
        "SUNDANESE LETTER ARCHAIC I"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x00002448u,
        0x00002448u,
        "MICR ON US SYMBOL"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x00002449u,
        0x00002449u,
        "MICR DASH SYMBOL"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x00002B7Au,
        0x00002B7Au,
        "LEFTWARDS TRIANGLE-HEADED ARROW WITH DOUBLE VERTICAL STROKE"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x00002B7Cu,
        0x00002B7Cu,
        "RIGHTWARDS TRIANGLE-HEADED ARROW WITH DOUBLE VERTICAL STROKE"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x0000AA6Eu,
        0x0000AA6Eu,
        "MYANMAR LETTER KHAMTI LLA"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x000122D4u,
        0x000122D4u,
        "CUNEIFORM SIGN NU11 TENU"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x000122D5u,
        0x000122D5u,
        "CUNEIFORM SIGN NU11 OVER NU11 BUR OVER BUR"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x00012327u,
        0x00012327u,
        "CUNEIFORM SIGN KALAM"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x0001680Bu,
        0x0001680Bu,
        "BAMUM LETTER PHASE-A MAEMGBIEE"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x00016881u,
        0x00016881u,
        "BAMUM LETTER PHASE-B PUNGGAAM"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x0001688Eu,
        0x0001688Eu,
        "BAMUM LETTER PHASE-B NGGOM"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x000168DCu,
        0x000168DCu,
        "BAMUM LETTER PHASE-C SHETFON"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x0001697Du,
        0x0001697Du,
        "BAMUM LETTER PHASE-E NGGOP"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x00016E56u,
        0x00016E56u,
        "MEDEFAIDRIN CAPITAL LETTER H"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x00016E57u,
        0x00016E57u,
        "MEDEFAIDRIN CAPITAL LETTER NG"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x00016E76u,
        0x00016E76u,
        "MEDEFAIDRIN SMALL LETTER H"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x00016E77u,
        0x00016E77u,
        "MEDEFAIDRIN SMALL LETTER NG"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x0001B001u,
        0x0001B001u,
        "HENTAIGANA LETTER E-1"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x0001D0C5u,
        0x0001D0C5u,
        "BYZANTINE MUSICAL SYMBOL FTHORA SKLIRON CHROMA VASIS"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x0001E899u,
        0x0001E899u,
        "MENDE KIKAKUI SYLLABLE M172 MBO"
    },
    {
        SUCS_VERSION_0_1_0,
        SUCS_SUVMP_ACTION_RENAME,
        SUCS_SUVMP_REASON_HISTORICAL_CORRECTION,
        0x0001E89Au,
        0x0001E89Au,
        "MENDE KIKAKUI SYLLABLE M174 MBOO"
    },
};

static const sucs_suvmp_registry_t sucs_suvmp_builtin_registry = {
    sucs_suvmp_default_rules,
    sizeof(sucs_suvmp_default_rules) / sizeof(sucs_suvmp_default_rules[0]),
    sizeof(sucs_suvmp_default_rules) / sizeof(sucs_suvmp_default_rules[0]),
    true
};

/* ========================================================================
 * Freestanding String & Validation Helpers
 * ======================================================================== */

static uint16_t suvmp_strlen_bounded(const char *s) {
    uint16_t len = 0;
    if (s == NULL) {
        return 0;
    }
    while (s[len] != '\0' && len < 0xFFFFu) {
        len++;
    }
    return len;
}

static bool suvmp_state_holds_character(sucs_suvmp_state_t state) {
    return state == SUCS_SUVMP_STATE_ACTIVE ||
           state == SUCS_SUVMP_STATE_RENAMED ||
           state == SUCS_SUVMP_STATE_RELOCATED_TO;
}

static int suvmp_validate_cp(sucs_char_t cp) {
    if (cp > SUCS_MAX_CODEPOINT) {
        return SUCS_SUVMP_ERR_INVALID_CP;
    }
    if (!sucs_is_valid(cp)) {
        return SUCS_SUVMP_ERR_TRAP_OR_SENTINEL;
    }
    return SUCS_SUVMP_OK;
}

/* Version 0.0.0 is never a valid SuperUnicode version: 0.1.0 is the
 * first release. Values above the packed 24-bit representation are also
 * invalid. There is deliberately no "implicit initial state" fallback. */
static bool suvmp_version_valid(sucs_version_t v) {
    return SUCS_VERSION_IS_VALID(v);
}

/* A registry with rules but no backing array is malformed, not empty.
 * Public queries must fail rather than read a NULL array. */
static bool suvmp_registry_usable(const sucs_suvmp_registry_t *reg) {
    return reg != NULL &&
           (reg->count == 0u || reg->rules != NULL);
}

static void suvmp_reset_resolution(sucs_suvmp_resolution_t *res,
                                   sucs_version_t           version,
                                   sucs_char_t              cp) {
    res->state = SUCS_SUVMP_STATE_UNALLOCATED;
    res->reason = SUCS_SUVMP_REASON_NONE;
    res->queried_version = version;
    res->mutated_in_version = 0u;
    res->queried_cp = cp;
    res->origin_cp = cp;
    res->redirect_cp = SUCS_INVALID_CODEPOINT;
    res->name = NULL;
    res->name_length = 0u;
}

static void suvmp_eval_baseline(const sucs_suvmp_registry_t *reg,
                                sucs_version_t               version,
                                sucs_char_t                  cp,
                                sucs_suvmp_resolution_t     *out_res) {
    suvmp_reset_resolution(out_res, version, cp);

    if (!reg->include_ucd_baseline || !sucs_is_unicode_compat(cp)) {
        return;
    }

    const char *ucd_name = sucs_ucd_get_name(cp);
    if (ucd_name != NULL) {
        out_res->state = SUCS_SUVMP_STATE_ACTIVE;
        out_res->reason = SUCS_SUVMP_REASON_NONE;
        out_res->mutated_in_version = SUCS_VERSION_0_1_0;
        out_res->name = ucd_name;
        out_res->name_length = sucs_ucd_name_length(cp);
    }
}

/* Evaluates cp against rules[0 .. limit_idx - 1] with effective_version <= version.
 * Because limit_idx strictly decreases on every recursive call and depth is capped,
 * termination is guaranteed in freestanding stack space. */
static void suvmp_eval_cp(const sucs_suvmp_registry_t *reg,
                          sucs_version_t               version,
                          sucs_char_t                  cp,
                          size_t                       limit_idx,
                          uint32_t                     depth,
                          sucs_suvmp_resolution_t     *out_res) {
    if (depth >= SUCS_SUVMP_MAX_CHAIN_DEPTH) {
        suvmp_reset_resolution(out_res, version, cp);
        return;
    }

    for (size_t k = limit_idx; k > 0u; k--) {
        size_t idx = k - 1u;
        const sucs_suvmp_rule_t *r = &reg->rules[idx];

        if (r->effective_version > version) {
            continue;
        }

        if (r->action == SUCS_SUVMP_ACTION_ALLOCATE && r->target_cp == cp) {
            suvmp_reset_resolution(out_res, version, cp);
            out_res->state = SUCS_SUVMP_STATE_ACTIVE;
            out_res->reason = r->reason;
            out_res->mutated_in_version = r->effective_version;
            out_res->origin_cp = cp;
            out_res->name = r->name;
            out_res->name_length = suvmp_strlen_bounded(r->name);
            return;
        }

        if (r->action == SUCS_SUVMP_ACTION_DELETE && r->source_cp == cp) {
            suvmp_reset_resolution(out_res, version, cp);
            out_res->state = SUCS_SUVMP_STATE_DELETED;
            out_res->reason = r->reason;
            out_res->mutated_in_version = r->effective_version;
            return;
        }

        if (r->action == SUCS_SUVMP_ACTION_RENAME && r->source_cp == cp) {
            sucs_suvmp_resolution_t prev;
            suvmp_eval_cp(reg, r->effective_version, cp, idx, depth + 1u, &prev);
            if (!suvmp_state_holds_character(prev.state)) {
                *out_res = prev;
                out_res->queried_version = version;
                return;
            }
            suvmp_reset_resolution(out_res, version, cp);
            out_res->state = SUCS_SUVMP_STATE_RENAMED;
            out_res->reason = r->reason;
            out_res->mutated_in_version = r->effective_version;
            out_res->origin_cp = prev.origin_cp;
            out_res->name = r->name;
            out_res->name_length = suvmp_strlen_bounded(r->name);
            return;
        }

        if (r->action == SUCS_SUVMP_ACTION_RELOCATE && r->target_cp == cp) {
            sucs_suvmp_resolution_t prev;
            suvmp_eval_cp(reg, r->effective_version, r->source_cp, idx, depth + 1u, &prev);
            if (!suvmp_state_holds_character(prev.state)) {
                /* Effective-baseline case: the source was already removed
                 * from the generated UCD database when the relocation was
                 * baked in. A named relocation rule is the authoritative
                 * record of the move, so it still lands at the target. */
                if (prev.state == SUCS_SUVMP_STATE_UNALLOCATED && r->name != NULL) {
                    suvmp_reset_resolution(out_res, version, cp);
                    out_res->state = SUCS_SUVMP_STATE_RELOCATED_TO;
                    out_res->reason = r->reason;
                    out_res->mutated_in_version = r->effective_version;
                    out_res->origin_cp = prev.origin_cp;
                    out_res->name = r->name;
                    out_res->name_length = suvmp_strlen_bounded(r->name);
                    return;
                }
                suvmp_eval_cp(reg, version, cp, idx, depth + 1u, out_res);
                return;
            }
            suvmp_reset_resolution(out_res, version, cp);
            out_res->state = SUCS_SUVMP_STATE_RELOCATED_TO;
            out_res->reason = r->reason;
            out_res->mutated_in_version = r->effective_version;
            out_res->origin_cp = prev.origin_cp;
            if (r->name != NULL) {
                out_res->name = r->name;
                out_res->name_length = suvmp_strlen_bounded(r->name);
            } else {
                out_res->name = prev.name;
                out_res->name_length = prev.name_length;
            }
            return;
        }

        if (r->action == SUCS_SUVMP_ACTION_MERGE && r->source_cp == cp) {
            sucs_suvmp_resolution_t prev;
            suvmp_eval_cp(reg, r->effective_version, cp, idx, depth + 1u, &prev);
            if (!suvmp_state_holds_character(prev.state) &&
                prev.state != SUCS_SUVMP_STATE_UNALLOCATED) {
                *out_res = prev;
                out_res->queried_version = version;
                return;
            }
            /* The source held a character before this rule, or is already
             * absent from the effective baseline (duplicate merged away at
             * generation time): either way it is absorbed by the target.
             * The target itself is NOT matched by this branch, so it keeps
             * resolving to its own character unchanged. */
            suvmp_reset_resolution(out_res, version, cp);
            out_res->state = SUCS_SUVMP_STATE_MERGED_FROM;
            out_res->reason = r->reason;
            out_res->mutated_in_version = r->effective_version;
            out_res->origin_cp = prev.origin_cp;
            out_res->redirect_cp = r->target_cp;
            return;
        }

        if (r->action == SUCS_SUVMP_ACTION_RELOCATE && r->source_cp == cp) {
            sucs_suvmp_resolution_t prev;
            suvmp_eval_cp(reg, r->effective_version, cp, idx, depth + 1u, &prev);
            if (!suvmp_state_holds_character(prev.state)) {
                /* Effective-baseline case (see target branch above): the
                 * source is already absent from the generated database,
                 * but the named rule still records the move away from it. */
                if (prev.state == SUCS_SUVMP_STATE_UNALLOCATED && r->name != NULL) {
                    suvmp_reset_resolution(out_res, version, cp);
                    out_res->state = SUCS_SUVMP_STATE_RELOCATED_FROM;
                    out_res->reason = r->reason;
                    out_res->mutated_in_version = r->effective_version;
                    out_res->origin_cp = prev.origin_cp;
                    out_res->redirect_cp = r->target_cp;
                    return;
                }
                *out_res = prev;
                out_res->queried_version = version;
                return;
            }
            suvmp_reset_resolution(out_res, version, cp);
            out_res->state = SUCS_SUVMP_STATE_RELOCATED_FROM;
            out_res->reason = r->reason;
            out_res->mutated_in_version = r->effective_version;
            out_res->redirect_cp = r->target_cp;
            return;
        }
    }

    suvmp_eval_baseline(reg, version, cp, out_res);
}

/* ========================================================================
 * Policy Metadata Helpers
 * ======================================================================== */

const char *sucs_suvmp_policy_name(void) {
    return SUCS_MUTABILITY_POLICY_NAME;
}

const char *sucs_suvmp_policy_acronym(void) {
    return SUCS_MUTABILITY_POLICY_ACRONYM;
}

const char *sucs_suvmp_reason_name(sucs_suvmp_reason_t reason) {
    switch (reason) {
        case SUCS_SUVMP_REASON_NONE:                   return "NONE";
        case SUCS_SUVMP_REASON_WRONG_NAME:             return "WRONG_NAME";
        case SUCS_SUVMP_REASON_MISREPRESENTATIVE:      return "MISREPRESENTATIVE";
        case SUCS_SUVMP_REASON_DEPRECATED:             return "DEPRECATED";
        case SUCS_SUVMP_REASON_VERSIONED_ALLOC:        return "VERSIONED_ALLOC";
        case SUCS_SUVMP_REASON_REORGANIZED:            return "REORGANIZED";
        case SUCS_SUVMP_REASON_CLARIFICATION:          return "CLARIFICATION";
        case SUCS_SUVMP_REASON_DUPLICATE:              return "DUPLICATE";
        case SUCS_SUVMP_REASON_MISCLASSIFIED:          return "MISCLASSIFIED";
        case SUCS_SUVMP_REASON_HISTORICAL_CORRECTION:  return "HISTORICAL_CORRECTION";
        case SUCS_SUVMP_REASON_SEMANTIC_CORRECTION:    return "SEMANTIC_CORRECTION";
        case SUCS_SUVMP_REASON_COMPATIBILITY:          return "COMPATIBILITY";
        case SUCS_SUVMP_REASON_REPLACEMENT:            return "REPLACEMENT";
        default:                                       return "UNKNOWN";
    }
}

const char *sucs_suvmp_action_name(sucs_suvmp_action_t action) {
    switch (action) {
        case SUCS_SUVMP_ACTION_ALLOCATE: return "ALLOCATE";
        case SUCS_SUVMP_ACTION_RENAME:   return "RENAME";
        case SUCS_SUVMP_ACTION_RELOCATE: return "RELOCATE";
        case SUCS_SUVMP_ACTION_DELETE:   return "DELETE";
        case SUCS_SUVMP_ACTION_MERGE:    return "MERGE";
        default:                         return "UNKNOWN";
    }
}

const char *sucs_suvmp_state_name(sucs_suvmp_state_t state) {
    switch (state) {
        case SUCS_SUVMP_STATE_UNALLOCATED:    return "UNALLOCATED";
        case SUCS_SUVMP_STATE_ACTIVE:         return "ACTIVE";
        case SUCS_SUVMP_STATE_RENAMED:        return "RENAMED";
        case SUCS_SUVMP_STATE_RELOCATED_TO:   return "RELOCATED_TO";
        case SUCS_SUVMP_STATE_RELOCATED_FROM: return "RELOCATED_FROM";
        case SUCS_SUVMP_STATE_DELETED:        return "DELETED";
        case SUCS_SUVMP_STATE_MERGED_FROM:    return "MERGED_FROM";
        default:                              return "UNKNOWN";
    }
}

/* ========================================================================
 * Registry Initialization & Mutations
 * ======================================================================== */

const sucs_suvmp_registry_t *sucs_suvmp_default_registry(void) {
    return &sucs_suvmp_builtin_registry;
}

int sucs_suvmp_registry_init(sucs_suvmp_registry_t *reg,
                             sucs_suvmp_rule_t     *buffer,
                             size_t                 capacity,
                             bool                   include_ucd_baseline) {
    if (reg == NULL || (capacity > 0u && buffer == NULL)) {
        return SUCS_SUVMP_ERR_NULL;
    }
    reg->rules = buffer;
    reg->count = 0u;
    reg->capacity = capacity;
    reg->include_ucd_baseline = include_ucd_baseline;
    return SUCS_SUVMP_OK;
}

int sucs_suvmp_add_rule(sucs_suvmp_registry_t   *reg,
                        const sucs_suvmp_rule_t *rule) {
    if (reg == NULL || rule == NULL || reg->rules == NULL) {
        return SUCS_SUVMP_ERR_NULL;
    }
    if (reg->count >= reg->capacity) {
        return SUCS_SUVMP_ERR_FULL;
    }

    int cp_check = SUCS_SUVMP_OK;
    if (!suvmp_version_valid(rule->effective_version)) {
        return SUCS_SUVMP_ERR_INVALID_ARG;
    }
    if ((int)rule->reason < (int)SUCS_SUVMP_REASON_NONE ||
        (int)rule->reason > (int)SUCS_SUVMP_REASON_REPLACEMENT) {
        return SUCS_SUVMP_ERR_INVALID_ARG;
    }
    switch (rule->action) {
        case SUCS_SUVMP_ACTION_ALLOCATE:
            cp_check = suvmp_validate_cp(rule->target_cp);
            if (cp_check != SUCS_SUVMP_OK) return cp_check;
            if (rule->name == NULL || rule->name[0] == '\0') {
                return SUCS_SUVMP_ERR_INVALID_ARG;
            }
            break;

        case SUCS_SUVMP_ACTION_RENAME:
            cp_check = suvmp_validate_cp(rule->source_cp);
            if (cp_check != SUCS_SUVMP_OK) return cp_check;
            if (rule->name == NULL || rule->name[0] == '\0') {
                return SUCS_SUVMP_ERR_INVALID_ARG;
            }
            break;

        case SUCS_SUVMP_ACTION_MERGE:
        case SUCS_SUVMP_ACTION_RELOCATE:
            cp_check = suvmp_validate_cp(rule->source_cp);
            if (cp_check != SUCS_SUVMP_OK) return cp_check;
            cp_check = suvmp_validate_cp(rule->target_cp);
            if (cp_check != SUCS_SUVMP_OK) return cp_check;
            if (rule->source_cp == rule->target_cp) {
                return SUCS_SUVMP_ERR_INVALID_ARG;
            }
            if (rule->name != NULL && rule->name[0] == '\0') {
                return SUCS_SUVMP_ERR_INVALID_ARG;
            }
            break;

        case SUCS_SUVMP_ACTION_DELETE:
            cp_check = suvmp_validate_cp(rule->source_cp);
            if (cp_check != SUCS_SUVMP_OK) return cp_check;
            break;

        default:
            return SUCS_SUVMP_ERR_INVALID_ARG;
    }

    /* Maintain chronological order by effective_version; preserve insertion order on ties */
    size_t pos = reg->count;
    while (pos > 0u && reg->rules[pos - 1u].effective_version > rule->effective_version) {
        reg->rules[pos] = reg->rules[pos - 1u];
        pos--;
    }
    reg->rules[pos] = *rule;
    reg->count++;
    return SUCS_SUVMP_OK;
}

int sucs_suvmp_allocate(sucs_suvmp_registry_t *reg,
                        sucs_version_t         version,
                        sucs_char_t            cp,
                        const char            *name) {
    sucs_suvmp_rule_t rule;
    rule.effective_version = version;
    rule.action = SUCS_SUVMP_ACTION_ALLOCATE;
    rule.reason = SUCS_SUVMP_REASON_VERSIONED_ALLOC;
    rule.source_cp = cp;
    rule.target_cp = cp;
    rule.name = name;
    return sucs_suvmp_add_rule(reg, &rule);
}

int sucs_suvmp_rename(sucs_suvmp_registry_t *reg,
                      sucs_version_t         version,
                      sucs_char_t            cp,
                      const char            *new_name,
                      sucs_suvmp_reason_t    reason) {
    sucs_suvmp_rule_t rule;
    rule.effective_version = version;
    rule.action = SUCS_SUVMP_ACTION_RENAME;
    rule.reason = reason;
    rule.source_cp = cp;
    rule.target_cp = cp;
    rule.name = new_name;
    return sucs_suvmp_add_rule(reg, &rule);
}

int sucs_suvmp_relocate(sucs_suvmp_registry_t *reg,
                        sucs_version_t         version,
                        sucs_char_t            old_cp,
                        sucs_char_t            new_cp,
                        const char            *new_name,
                        sucs_suvmp_reason_t    reason) {
    sucs_suvmp_rule_t rule;
    rule.effective_version = version;
    rule.action = SUCS_SUVMP_ACTION_RELOCATE;
    rule.reason = reason;
    rule.source_cp = old_cp;
    rule.target_cp = new_cp;
    rule.name = new_name;
    return sucs_suvmp_add_rule(reg, &rule);
}

int sucs_suvmp_delete(sucs_suvmp_registry_t *reg,
                      sucs_version_t         version,
                      sucs_char_t            cp,
                      sucs_suvmp_reason_t    reason) {
    sucs_suvmp_rule_t rule;
    rule.effective_version = version;
    rule.action = SUCS_SUVMP_ACTION_DELETE;
    rule.reason = reason;
    rule.source_cp = cp;
    rule.target_cp = cp;
    rule.name = NULL;
    return sucs_suvmp_add_rule(reg, &rule);
}

int sucs_suvmp_merge(sucs_suvmp_registry_t *reg,
                     sucs_version_t         version,
                     sucs_char_t            source_cp,
                     sucs_char_t            target_cp,
                     sucs_suvmp_reason_t    reason) {
    sucs_suvmp_rule_t rule;
    rule.effective_version = version;
    rule.action = SUCS_SUVMP_ACTION_MERGE;
    rule.reason = reason;
    rule.source_cp = source_cp;
    rule.target_cp = target_cp;
    rule.name = NULL;
    return sucs_suvmp_add_rule(reg, &rule);
}

/* ========================================================================
 * Version-Controlled Resolution & Lookup API
 * ======================================================================== */

bool sucs_suvmp_resolve(const sucs_suvmp_registry_t *reg,
                        sucs_version_t               version,
                        sucs_char_t                  cp,
                        sucs_suvmp_resolution_t     *out_res) {
    if (out_res == NULL) {
        return false;
    }

    const sucs_suvmp_registry_t *active_reg =
        (reg != NULL) ? reg : sucs_suvmp_default_registry();

    suvmp_reset_resolution(out_res, version, cp);
    if (!suvmp_version_valid(version) || !suvmp_registry_usable(active_reg) ||
        suvmp_validate_cp(cp) != SUCS_SUVMP_OK) {
        return false;
    }

    suvmp_eval_cp(active_reg, version, cp, active_reg->count, 0u, out_res);
    return suvmp_state_holds_character(out_res->state);
}

const char *sucs_suvmp_get_name(const sucs_suvmp_registry_t *reg,
                                sucs_version_t               version,
                                sucs_char_t                  cp,
                                uint16_t                    *out_len) {
    sucs_suvmp_resolution_t res;
    if (!sucs_suvmp_resolve(reg, version, cp, &res)) {
        if (out_len != NULL) {
            *out_len = 0u;
        }
        return NULL;
    }
    if (out_len != NULL) {
        *out_len = res.name_length;
    }
    return res.name;
}

uint16_t sucs_suvmp_get_name_copy(const sucs_suvmp_registry_t *reg,
                                  sucs_version_t               version,
                                  sucs_char_t                  cp,
                                  char                        *out_buf,
                                  uint16_t                     buf_size) {
    if (out_buf == NULL || buf_size == 0u) {
        return 0u;
    }

    sucs_suvmp_resolution_t res;
    if (!sucs_suvmp_resolve(reg, version, cp, &res) || res.name == NULL) {
        out_buf[0] = '\0';
        return 0u;
    }

    if (res.name_length >= buf_size) {
        out_buf[0] = '\0';
        return 0u;
    }

    for (uint16_t i = 0u; i < res.name_length; i++) {
        out_buf[i] = res.name[i];
    }
    out_buf[res.name_length] = '\0';
    return res.name_length;
}

bool sucs_suvmp_is_allocated(const sucs_suvmp_registry_t *reg,
                             sucs_version_t               version,
                             sucs_char_t                  cp) {
    sucs_suvmp_resolution_t res;
    return sucs_suvmp_resolve(reg, version, cp, &res);
}

sucs_char_t sucs_suvmp_follow_relocation(const sucs_suvmp_registry_t *reg,
                                         sucs_version_t               version,
                                         sucs_char_t                  cp) {
    const sucs_suvmp_registry_t *active_reg =
        (reg != NULL) ? reg : sucs_suvmp_default_registry();

    if (!suvmp_version_valid(version) ||
        !suvmp_registry_usable(active_reg) ||
        suvmp_validate_cp(cp) != SUCS_SUVMP_OK) {
        return SUCS_INVALID_CODEPOINT;
    }

    sucs_char_t cur = cp;
    for (uint32_t step = 0u; step < SUCS_SUVMP_MAX_CHAIN_DEPTH; step++) {
        sucs_suvmp_resolution_t res;
        sucs_suvmp_resolve(active_reg, version, cur, &res);

        if (suvmp_state_holds_character(res.state)) {
            return cur;
        }
        if (res.state == SUCS_SUVMP_STATE_RELOCATED_FROM &&
            res.redirect_cp != SUCS_INVALID_CODEPOINT) {
            cur = res.redirect_cp;
            continue;
        }
        return SUCS_INVALID_CODEPOINT;
    }

    return SUCS_INVALID_CODEPOINT;
}

sucs_char_t sucs_suvmp_follow_merge(const sucs_suvmp_registry_t *reg,
                                    sucs_version_t               version,
                                    sucs_char_t                  cp) {
    const sucs_suvmp_registry_t *active_reg =
        (reg != NULL) ? reg : sucs_suvmp_default_registry();

    if (!suvmp_version_valid(version) ||
        !suvmp_registry_usable(active_reg) ||
        suvmp_validate_cp(cp) != SUCS_SUVMP_OK) {
        return SUCS_INVALID_CODEPOINT;
    }

    sucs_char_t cur = cp;
    for (uint32_t step = 0u; step < SUCS_SUVMP_MAX_CHAIN_DEPTH; step++) {
        sucs_suvmp_resolution_t res;
        sucs_suvmp_resolve(active_reg, version, cur, &res);

        if (suvmp_state_holds_character(res.state)) {
            return cur;
        }
        if (res.state == SUCS_SUVMP_STATE_MERGED_FROM &&
            res.redirect_cp != SUCS_INVALID_CODEPOINT) {
            cur = res.redirect_cp;
            continue;
        }
        return SUCS_INVALID_CODEPOINT;
    }

    return SUCS_INVALID_CODEPOINT;
}

size_t sucs_suvmp_get_history(const sucs_suvmp_registry_t *reg,
                              sucs_char_t                  cp,
                              sucs_suvmp_history_entry_t  *out,
                              size_t                       capacity) {
    const sucs_suvmp_registry_t *active_reg =
        (reg != NULL) ? reg : sucs_suvmp_default_registry();
    size_t total = 0u;
    size_t i;

    /* Registry order is chronological (sorted by effective_version on
     * insertion; later insertion wins ties), so a single forward scan
     * yields the version sequence of every mutation that named this
     * codepoint as source or target. */
    if (!suvmp_registry_usable(active_reg) ||
        suvmp_validate_cp(cp) != SUCS_SUVMP_OK) {
        return 0u;
    }
    for (i = 0u; i < active_reg->count; i++) {
        const sucs_suvmp_rule_t *r = &active_reg->rules[i];
        if (r->source_cp != cp && r->target_cp != cp) {
            continue;
        }
        if (out != NULL && total < capacity) {
            sucs_suvmp_history_entry_t *e = &out[total];
            e->version = r->effective_version;
            e->action = r->action;
            e->reason = r->reason;
            e->source_cp = r->source_cp;
            e->target_cp = r->target_cp;
            e->name = r->name;
            e->name_length = (r->name != NULL)
                                 ? suvmp_strlen_bounded(r->name)
                                 : 0u;
        }
        total++;
    }
    return total;
}
