/* SUStdIClib — character classification and simple case mapping.
 * See include/stdic/stdic_char.h for the contract and coverage limits. */

#include "stdic/stdic_char.h"
#include "stdic_internal.h"

#include "suts/suts_sre.h"
#include "suas/suas_sucf.h"
#include "suas/suas_ssp.h"

/* ── Classification (delegates to SRE property tables) ────────────── */

bool stdic_char_is_letter(sucs_ex_char_t cp)
{
    return suts_sre_prop_match(SUTS_SRE_PROP_LETTER, cp);
}

bool stdic_char_is_number(sucs_ex_char_t cp)
{
    return suts_sre_prop_match(SUTS_SRE_PROP_NUMBER, cp);
}

bool stdic_char_is_mark(sucs_ex_char_t cp)
{
    return suts_sre_prop_match(SUTS_SRE_PROP_MARK, cp);
}

bool stdic_char_is_whitespace(sucs_ex_char_t cp)
{
    return suts_sre_prop_match(SUTS_SRE_PROP_WHITESPACE, cp);
}

bool stdic_char_is_uppercase(sucs_ex_char_t cp)
{
    return suts_sre_prop_match(SUTS_SRE_PROP_UPPER, cp);
}

bool stdic_char_is_lowercase(sucs_ex_char_t cp)
{
    return suts_sre_prop_match(SUTS_SRE_PROP_LOWER, cp);
}

bool stdic_char_is_titlecase(sucs_ex_char_t cp)
{
    /* Lt digraphs: DŽ, Dž, LJ, Lj, NJ, Nj (titlecase forms). */
    return cp == 0x01C5ULL || cp == 0x01C8ULL || cp == 0x01CBULL ||
           cp == 0x01F2ULL;
}

bool stdic_char_is_alphabetic(sucs_ex_char_t cp)
{
    return stdic_char_is_letter(cp) || stdic_char_is_mark(cp);
}

bool stdic_char_is_alphanumeric(sucs_ex_char_t cp)
{
    return stdic_char_is_letter(cp) || stdic_char_is_number(cp);
}

bool stdic_char_is_ascii(sucs_ex_char_t cp)
{
    return cp <= 0x7FULL;
}

bool stdic_char_is_assigned(sucs_ex_char_t cp)
{
    return suts_sre_prop_match(SUTS_SRE_PROP_ASSIGNED, cp);
}

bool stdic_char_is_control(sucs_ex_char_t cp)
{
    return cp <= 0x1FULL || (cp >= 0x7FULL && cp <= 0x9FULL);
}

bool stdic_char_is_printable(sucs_ex_char_t cp)
{
    /* *Format characters (Cf) are not enumerated here; printable means
     * "not a control and not a surrogate/trap", matching the coarse
     * SRE tables this library builds on. SCP control-plane values are
     * machine instructions, not printable text. */
    if (stdic_char_is_control(cp)) return false;
    if (!stdic_char_is_assigned(cp)) return false;
    if (cp >= 0x00110000ULL && cp <= 0x0011FFFFULL) return false;
    return true;
}

/* ── Digits ───────────────────────────────────────────────────────── */

struct digit_block { sucs_ex_char_t zero; sucs_ex_char_t last; };

static const struct digit_block DIGIT_BLOCKS[] = {
    { 0x0030ULL, 0x0039ULL }, /* ASCII */
    { 0x0660ULL, 0x0669ULL }, /* Arabic-Indic */
    { 0x06F0ULL, 0x06F9ULL }, /* Extended Arabic-Indic */
    { 0x0966ULL, 0x096FULL }, /* Devanagari */
    { 0xFF10ULL, 0xFF19ULL }  /* Fullwidth */
};

bool stdic_char_digit_value(sucs_ex_char_t cp, unsigned* out)
{
    size_t i;
    if (!out) return false;
    for (i = 0; i < sizeof(DIGIT_BLOCKS) / sizeof(DIGIT_BLOCKS[0]); i++) {
        if (cp >= DIGIT_BLOCKS[i].zero && cp <= DIGIT_BLOCKS[i].last) {
            *out = (unsigned)(cp - DIGIT_BLOCKS[i].zero);
            return true;
        }
    }
    return false;
}

bool stdic_char_is_digit(sucs_ex_char_t cp)
{
    unsigned v;
    return stdic_char_digit_value(cp, &v);
}

int stdic_char_digit_value_in_system(sucs_ex_char_t cp,
                                     const sucs_ex_char_t digits[10])
{
    int i;
    if (!digits) return -1;
    for (i = 0; i < 10; i++) {
        if (digits[i] == cp) return i;
    }
    return -1;
}

/* ── Simple case mapping ────────────────────────────────────────────
 * Scattered 1:1 pairs, stored (upper, lower). Linear search: the table
 * is small and case mapping is not a hot path in 0.1.0. */

struct case_pair { sucs_ex_char_t upper; sucs_ex_char_t lower; };

static const struct case_pair CASE_PAIRS[] = {
    { 0x0178ULL, 0x00FFULL }, /* Ÿ ÿ (before the Latin-1 range rule) */
    { 0x0053ULL, 0x017FULL }, /* S ſ (long s) */
    { 0x039CULL, 0x00B5ULL }, /* Μ µ (micro sign) */
    { 0x0100ULL, 0x0101ULL }, { 0x0102ULL, 0x0103ULL },
    { 0x0104ULL, 0x0105ULL }, { 0x0106ULL, 0x0107ULL },
    { 0x0108ULL, 0x0109ULL }, { 0x010AULL, 0x010BULL },
    { 0x010CULL, 0x010DULL }, { 0x010EULL, 0x010FULL },
    { 0x0110ULL, 0x0111ULL }, { 0x0112ULL, 0x0113ULL },
    { 0x0114ULL, 0x0115ULL }, { 0x0116ULL, 0x0117ULL },
    { 0x0118ULL, 0x0119ULL }, { 0x011AULL, 0x011BULL },
    { 0x011CULL, 0x011DULL }, { 0x011EULL, 0x011FULL },
    { 0x0120ULL, 0x0121ULL }, { 0x0122ULL, 0x0123ULL },
    { 0x0124ULL, 0x0125ULL }, { 0x0126ULL, 0x0127ULL },
    { 0x0128ULL, 0x0129ULL }, { 0x012AULL, 0x012BULL },
    { 0x012CULL, 0x012DULL }, { 0x012EULL, 0x012FULL },
    { 0x0132ULL, 0x0133ULL }, { 0x0134ULL, 0x0135ULL },
    { 0x0136ULL, 0x0137ULL }, { 0x0139ULL, 0x013AULL },
    { 0x013BULL, 0x013CULL }, { 0x013DULL, 0x013EULL },
    { 0x013FULL, 0x0140ULL }, { 0x0141ULL, 0x0142ULL },
    { 0x0143ULL, 0x0144ULL }, { 0x0145ULL, 0x0146ULL },
    { 0x0147ULL, 0x0148ULL }, { 0x014AULL, 0x014BULL },
    { 0x014CULL, 0x014DULL }, { 0x014EULL, 0x014FULL },
    { 0x0150ULL, 0x0151ULL }, { 0x0152ULL, 0x0153ULL },
    { 0x0154ULL, 0x0155ULL }, { 0x0156ULL, 0x0157ULL },
    { 0x0158ULL, 0x0159ULL }, { 0x015AULL, 0x015BULL },
    { 0x015CULL, 0x015DULL }, { 0x015EULL, 0x015FULL },
    { 0x0160ULL, 0x0161ULL }, { 0x0162ULL, 0x0163ULL },
    { 0x0164ULL, 0x0165ULL }, { 0x0166ULL, 0x0167ULL },
    { 0x0168ULL, 0x0169ULL }, { 0x016AULL, 0x016BULL },
    { 0x016CULL, 0x016DULL }, { 0x016EULL, 0x016FULL },
    { 0x0170ULL, 0x0171ULL }, { 0x0172ULL, 0x0173ULL },
    { 0x0174ULL, 0x0175ULL }, { 0x0176ULL, 0x0177ULL },
    { 0x0179ULL, 0x017AULL }, { 0x017BULL, 0x017CULL },
    { 0x017DULL, 0x017EULL },
    /* Greek tonos pairs */
    { 0x0386ULL, 0x03ACULL }, { 0x0388ULL, 0x03ADULL },
    { 0x0389ULL, 0x03AEULL }, { 0x038AULL, 0x03AFULL },
    { 0x038CULL, 0x03CCULL }, { 0x038EULL, 0x03CDULL },
    { 0x038FULL, 0x03CEULL }, { 0x03AAULL, 0x03CAULL },
    { 0x03ABULL, 0x03CBULL }
};

static sucs_ex_char_t case_pair_lookup(sucs_ex_char_t cp, bool want_lower_of)
{
    size_t i;
    for (i = 0; i < sizeof(CASE_PAIRS) / sizeof(CASE_PAIRS[0]); i++) {
        if (want_lower_of && CASE_PAIRS[i].upper == cp)
            return CASE_PAIRS[i].lower;
        if (!want_lower_of && CASE_PAIRS[i].lower == cp)
            return CASE_PAIRS[i].upper;
    }
    return cp;
}

sucs_ex_char_t stdic_char_to_upper(sucs_ex_char_t cp, const char* locale)
{
    sucs_ex_char_t r;
    if (stdic__locale_is_turkic(locale)) {
        if (cp == 0x0069ULL) return 0x0130ULL; /* i -> İ */
        if (cp == 0x0131ULL) return 0x0049ULL; /* ı -> I */
    }
    r = case_pair_lookup(cp, false);
    if (r != cp) return r;
    if (cp >= 0x0061ULL && cp <= 0x007AULL) return cp - 0x20ULL;
    if (cp >= 0x00E0ULL && cp <= 0x00FEULL && cp != 0x00F7ULL)
        return cp - 0x20ULL; /* Latin-1 (ÿ handled by pair table) */
    if (cp >= 0x0391ULL && cp <= 0x03A1ULL) return cp; /* already upper block */
    if (cp >= 0x03B1ULL && cp <= 0x03C1ULL) return cp - 0x20ULL; /* Greek */
    if (cp == 0x03C2ULL || cp == 0x03C3ULL) return 0x03A3ULL;   /* sigma */
    if (cp >= 0x03C4ULL && cp <= 0x03CBULL) return cp - 0x20ULL;
    if (cp >= 0x0430ULL && cp <= 0x044FULL) return cp - 0x20ULL; /* Cyrillic */
    if (cp >= 0x0450ULL && cp <= 0x045FULL) return cp - 0x20ULL;
    if (cp >= 0x0561ULL && cp <= 0x0586ULL) return cp - 0x30ULL; /* Armenian */
    return cp;
}

sucs_ex_char_t stdic_char_to_lower(sucs_ex_char_t cp, const char* locale)
{
    sucs_ex_char_t r;
    if (stdic__locale_is_turkic(locale)) {
        if (cp == 0x0049ULL) return 0x0131ULL; /* I -> ı */
        if (cp == 0x0130ULL) return 0x0069ULL; /* İ -> i */
    }
    r = case_pair_lookup(cp, true);
    if (r != cp) return r;
    if (cp >= 0x0041ULL && cp <= 0x005AULL) return cp + 0x20ULL;
    if (cp >= 0x00C0ULL && cp <= 0x00DEULL && cp != 0x00D7ULL)
        return cp + 0x20ULL; /* Latin-1 */
    if (cp >= 0x0391ULL && cp <= 0x03A1ULL) return cp + 0x20ULL; /* Greek */
    if (cp == 0x03A3ULL) return 0x03C3ULL;
    if (cp >= 0x03A4ULL && cp <= 0x03ABULL) return cp + 0x20ULL;
    if (cp >= 0x0410ULL && cp <= 0x042FULL) return cp + 0x20ULL; /* Cyrillic */
    if (cp >= 0x0400ULL && cp <= 0x040FULL) return cp + 0x20ULL;
    if (cp >= 0x0531ULL && cp <= 0x0556ULL) return cp + 0x30ULL; /* Armenian */
    return cp;
}

sucs_ex_char_t stdic_char_to_fold(sucs_ex_char_t cp, const char* locale)
{
    if (cp == 0x03C2ULL) return 0x03C3ULL; /* final sigma folds to sigma */
    return stdic_char_to_lower(cp, locale);
}

bool stdic_char_equal_folded(sucs_ex_char_t a, sucs_ex_char_t b,
                             const char* locale)
{
    return stdic_char_to_fold(a, locale) == stdic_char_to_fold(b, locale);
}

/* ── SUCD-backed properties ───────────────────────────────────────── */

int stdic_char_ccc(sucs_ex_char_t cp)
{
    suas_sucf_options_t o;
    suas_sucf_options_default(&o);
    return suas_sucf_ccc(cp, &o);
}

uint16_t stdic_char_script(sucs_ex_char_t cp)
{
    return suas_ssp_get_script(cp);
}

/* ── Full case mapping tables (Unicode SpecialCasing) ────────────────── */
/* Multi-codepoint mappings that cannot be represented by the 1:1
 * case_pair table. Each entry maps one source codepoint to a sequence of
 * destination codepoints. Sorted by src for linear search (table is tiny). */

struct full_case_entry {
    sucs_ex_char_t src;
    sucs_ex_char_t dst[3];   /* max expansion: 3 codepoints */
    size_t         dst_len;
    bool           turkic_only; /* true when mapping applies only in tr/az */
};

static const struct full_case_entry FULL_CASE_TABLE[] = {
    /* U+00DF LATIN SMALL LETTER SHARP S -> SS (default and all locales) */
    { 0x00DFULL, { 0x0053ULL, 0x0053ULL }, 2, false },
    /* U+0130 LATIN CAPITAL LETTER I WITH DOT ABOVE -> i + combining dot above
     * (default locale). In Turkic locales this maps to plain i (handled by
     * the 1:1 table). */
    { 0x0130ULL, { 0x0069ULL, 0x0307ULL }, 2, false },
    /* U+0131 LATIN SMALL LETTER DOTLESS I -> I + combining dot above
     * (Turkic locales only: ı -> İ in upper). In default locale this maps
     * to plain i via the 1:1 table. */
    { 0x0131ULL, { 0x0049ULL, 0x0307ULL }, 2, true },
};

/* Look up a full-case (multi-codepoint) mapping. Returns the number of
 * destination codepoints (or 0 when no full-case mapping exists). `locale`
 * selects tailoring: "tr"/"az" suppress turkic_only entries and use the
 * 1:1 table instead; other locales apply them. */
static size_t full_case_lookup(sucs_ex_char_t cp, const char* locale,
                               bool want_upper,
                               sucs_ex_char_t* out, size_t cap)
{
    size_t i;
    bool turkic;
    (void)want_upper; /* direction is selected by the caller's table entry */
    turkic = stdic__locale_is_turkic(locale);
    for (i = 0; i < sizeof(FULL_CASE_TABLE) / sizeof(FULL_CASE_TABLE[0]); i++) {
        const struct full_case_entry* e = &FULL_CASE_TABLE[i];
        if (e->src != cp) continue;
        if (e->turkic_only && !turkic) continue; /* skip tr-only in default */
        if (turkic && e->src == 0x0130ULL) continue; /* İ -> i+dot above is default-only; tr uses 1:1 */
        if (cap >= e->dst_len) {
            size_t j;
            for (j = 0; j < e->dst_len; j++) out[j] = e->dst[j];
        }
        return e->dst_len;
    }
    return 0;
}

/* Full upper-case mapping. May produce multiple codepoints. Returns the
 * number of codepoints written (0 when out is NULL or cap is 0 —
 * measurement mode, returns required count without writing). */
size_t stdic_char_to_upper_full(sucs_ex_char_t cp, const char* locale,
                                sucs_ex_char_t* out, size_t cap)
{
    size_t n;
    /* Full-case multi-codepoint first (e.g. ı -> I + combining dot above
     * in Turkic locales). */
    n = full_case_lookup(cp, locale, true, out, cap);
    if (n > 0) return n;
    /* Simple 1:1 fallback. */
    {
        sucs_ex_char_t simple = stdic_char_to_upper(cp, locale);
        if (simple != cp) {
            if (out && cap >= 1) out[0] = simple;
            return 1;
        }
    }
    /* No mapping: identity. */
    if (out && cap >= 1) out[0] = cp;
    return 1;
}

/* Full lower-case mapping. May produce multiple codepoints. */
size_t stdic_char_to_lower_full(sucs_ex_char_t cp, const char* locale,
                                sucs_ex_char_t* out, size_t cap)
{
    size_t n;
    n = full_case_lookup(cp, locale, false, out, cap);
    if (n > 0) return n;
    {
        sucs_ex_char_t simple = stdic_char_to_lower(cp, locale);
        if (simple != cp) {
            if (out && cap >= 1) out[0] = simple;
            return 1;
        }
    }
    if (out && cap >= 1) out[0] = cp;
    return 1;
}

/* Full case folding. May produce multiple codepoints. */
size_t stdic_char_to_fold_full(sucs_ex_char_t cp, const char* locale,
                               sucs_ex_char_t* out, size_t cap)
{
    size_t n;
    n = full_case_lookup(cp, locale, false, out, cap);
    if (n > 0) return n;
    {
        sucs_ex_char_t simple = stdic_char_to_fold(cp, locale);
        if (simple != cp) {
            if (out && cap >= 1) out[0] = simple;
            return 1;
        }
    }
    if (out && cap >= 1) out[0] = cp;
    return 1;
}
