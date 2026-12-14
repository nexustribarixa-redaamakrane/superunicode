# SUVMP Anomaly Review — Classification Register

**Standard ID:** Internal — SUVMP anomaly review  
**Status:** Draft — for review before implementation  
**Applies To:** SUVMP 0.1.0 mutation manifest (`superunicode/Public/0.1.0/sucd/SUVMutations.txt`) and all known character-name anomalies from the Unicode "List of Known Anomalies and Explanations"

---

## 1. Classification System

Every SUVMP anomaly candidate (existing or newly proposed) receives exactly one of the following classifications:

| Class | Meaning | Implementation |
|-------|---------|----------------|
| **CONFIRMED** | Strong evidence of a genuine naming error. Formal Unicode name alias exists, or the anomaly description states an objective factual error (wrong spelling, wrong letter, swapped components, misidentified function). | **Implement.** Add as a SUVMP RENAME/DELETE/MERGE/RELOCATE rule. |
| **DISPUTED** | Linguistic, historical, or interpretative disagreement exists. The anomaly rests on competing conventions, uncertain etymology, or community debate rather than an objective error. | **Do not implement.** Record the dispute; revisit when consensus forms. |
| **ALIAS** | An alternative valid name, not necessarily an error. The current name is acceptable; a different name would also work but is a preference, not a correction. | **Do not implement.** Record as a possible future alias only. |
| **REJECTED** | The proposed correction is inaccurate or unsupported. The current name is correct (intentional spelling, accurate description, or reflects encoding reality). | **Do not implement.** Record the rejection rationale. |

**Rule:** Only CONFIRMED entries are implemented in SUVMP. DISPUTED, ALIAS, and REJECTED entries are preserved in this document with evidence and reasoning, but no mutation rule is generated for them.

---

## 2. Existing SUVMP 0.1.0 Entries (already implemented)

These are the 41 RENAMEs, 13 DELETEs, and 5 MERGEs already compiled into `SUVMutations.txt`. All are classified here for completeness and audit.

### 2.1 RENAME — 41 entries (all CONFIRMED)

All 41 existing renames derive from formal Unicode 18.0 `NameAliases.txt` corrections or SuperUnicode policy decisions, each with strong evidence of a genuine naming error.

| CP | Current (effective) name | Raw UCD name | Classification | Evidence |
|----|-------------------------|--------------|----------------|----------|
| U+01A2 | LATIN CAPITAL LETTER GHA | LATIN CAPITAL LETTER OI | CONFIRMED | Formal Unicode alias; "neither pronounced 'oi' nor based on 'o' and 'i'" |
| U+01A3 | LATIN SMALL LETTER GHA | LATIN SMALL LETTER OI | CONFIRMED | Formal Unicode alias; same rationale |
| U+034F | COMBINING GRAPHEME SEPARATOR INHIBITOR | COMBINING GRAPHEME JOINER | CONFIRMED | Policy; "name does not describe the function" |
| U+0616 | ARABIC SMALL HIGH LIGATURE ALEF WITH YEH BARREE | ARABIC SMALL HIGH LIGATURE ALEF WITH LAM WITH YEH | CONFIRMED | Formal Unicode alias |
| U+0709 | SYRIAC SUBLINEAR COLON SKEWED LEFT | SYRIAC SUBLINEAR COLON SKEWED RIGHT | CONFIRMED | Formal Unicode alias; skewing direction misinterpreted |
| U+0CDE | KANNADA LETTER LLLA | KANNADA LETTER FA | CONFIRMED | Formal Unicode alias; "no Kannada letter 'fa'" |
| U+0E9D | LAO LETTER FO FON | LAO LETTER FO TAM | CONFIRMED | Formal Unicode alias; names swapped with U+0E9F |
| U+0E9F | LAO LETTER FO SUNG | LAO LETTER FO FAY | CONFIRMED | Formal Unicode alias; names swapped with U+0E9D |
| U+0EA3 | LAO LETTER RO | LAO LETTER LO LING | CONFIRMED | Formal Unicode alias; names swapped with U+0EA5 |
| U+0EA5 | LAO LETTER LO LOOT | LAO LETTER LO | CONFIRMED | Formal Unicode alias; names swapped with U+0EA3 |
| U+0FD0 | TIBETAN MARK BSKA-SHOG GI MGO RGYAN | TIBETAN MARK BKA-SHOG GI MGO RGYAN | CONFIRMED | Formal Unicode alias; "BSKA-" is a mistake for "BKA-" |
| U+11EC | HANGUL JONGSEONG IEUNG-KIYEOK | HANGUL JONGSEONG YESIEUNG-KIYEOK | CONFIRMED | Formal Unicode alias; "IEUNG" misinterpretation of "YESIEUNG" |
| U+11ED | HANGUL JONGSEONG IEUNG-SSANGKIYEOK | HANGUL JONGSEONG YESIEUNG-SSANGKIYEOK | CONFIRMED | Formal Unicode alias |
| U+11EE | HANGUL JONGSEONG SSANGIEUNG | HANGUL JONGSEONG SSANGYESIEUNG | CONFIRMED | Formal Unicode alias |
| U+11EF | HANGUL JONGSEONG IEUNG-KHIEUKH | HANGUL JONGSEONG YESIEUNG-KHIEUKH | CONFIRMED | Formal Unicode alias |
| U+1BBD | SUNDANESE LETTER BHA | SUNDANESE LETTER ARCHAIC I | CONFIRMED | Formal Unicode alias; mistaken identification |
| U+2118 | WEIERSTRASS ELLIPTIC FUNCTION | SCRIPT CAPITAL P | CONFIRMED | Formal Unicode alias; "not a capital P at all" |
| U+2448 | MICR ON US SYMBOL | OCR DASH | CONFIRMED | Formal Unicode alias; MICR symbols misinterpreted |
| U+2449 | MICR DASH SYMBOL | OCR CUSTOMER ACCOUNT NUMBER | CONFIRMED | Formal Unicode alias; MICR symbols misinterpreted |
| U+2B7A | LEFTWARDS TRIANGLE-HEADED ARROW WITH DOUBLE VERTICAL STROKE | LEFTWARDS TRIANGLE-HEADED ARROW WITH DOUBLE HORIZONTAL STROKE | CONFIRMED | Formal Unicode alias; copy/paste orientation error |
| U+2B7C | RIGHTWARDS TRIANGLE-HEADED ARROW WITH DOUBLE VERTICAL STROKE | RIGHTWARDS TRIANGLE-HEADED ARROW WITH DOUBLE HORIZONTAL STROKE | CONFIRMED | Formal Unicode alias; copy/paste orientation error |
| U+A015 | YI SYLLABLE ITERATION MARK | YI SYLLABLE WU | CONFIRMED | Formal Unicode alias; "not a syllable pronounced 'wu'" |
| U+AA6E | MYANMAR LETTER KHAMTI HHA | MYANMAR LETTER KHAMTI LLA | CONFIRMED | Formal Unicode alias; typo |
| U+FE18 | PRESENTATION FORM FOR VERTICAL RIGHT WHITE LENTICULAR BRACKET | PRESENTATION FORM FOR VERTICAL RIGHT WHITE LENTICULAR BRAKCET | CONFIRMED | Formal Unicode alias; spelling error "brakcet" |
| U+FEFF | BYTE ORDER MARK | ZERO WIDTH NO-BREAK SPACE | CONFIRMED | Policy; "naming it ZWNBSP was a mistake from the start" |
| U+122D4 | CUNEIFORM SIGN NU11 TENU | CUNEIFORM SIGN SHIR TENU | CONFIRMED | Formal Unicode alias; NU11 mistaken as SHIR |
| U+122D5 | CUNEIFORM SIGN SHIR OVER SHIR BUR OVER BUR | CUNEIFORM SIGN NU11 OVER NU11 BUR OVER BUR | CONFIRMED | Formal Unicode alias; NU11 mistaken as SHIR |
| U+12327 | CUNEIFORM SIGN KALAM | CUNEIFORM SIGN UN GUNU | CONFIRMED | Formal Unicode alias; glyph mix-up |
| U+1680B | BAMUM LETTER PHASE-A MAEMBGBIEE | BAMUM LETTER PHASE-A MAEMGBIEE | CONFIRMED | Formal Unicode alias; typo |
| U+16881 | BAMUM LETTER PHASE-B PUNGAAM | BAMUM LETTER PHASE-B PUNGGAAM | CONFIRMED | Formal Unicode alias; typo |
| U+1688E | BAMUM LETTER PHASE-B NGOM | BAMUM LETTER PHASE-B NGGOM | CONFIRMED | Formal Unicode alias; typo |
| U+168DC | BAMUM LETTER PHASE-C SETFON | BAMUM LETTER PHASE-C SHETFON | CONFIRMED | Formal Unicode alias; typo |
| U+1697D | BAMUM LETTER PHASE-E NGOP | BAMUM LETTER PHASE-E NGGOP | CONFIRMED | Formal Unicode alias; typo |
| U+16E56 | MEDEFAIDRIN CAPITAL LETTER HP | MEDEFAIDRIN CAPITAL LETTER H | CONFIRMED | Formal Unicode alias; mistransliteration (HP→H) |
| U+16E57 | MEDEFAIDRIN CAPITAL LETTER NY | MEDEFAIDRIN CAPITAL LETTER NG | CONFIRMED | Formal Unicode alias; mistransliteration (NY→NG) |
| U+16E76 | MEDEFAIDRIN SMALL LETTER HP | MEDEFAIDRIN SMALL LETTER H | CONFIRMED | Formal Unicode alias; mistransliteration |
| U+16E77 | MEDEFAIDRIN SMALL LETTER NY | MEDEFAIDRIN SMALL LETTER NG | CONFIRMED | Formal Unicode alias; mistransliteration |
| U+1B001 | HENTAIGANA LETTER ARCHAIC YE | HIRAGANA LETTER E-1 | CONFIRMED | Formal Unicode alias (ALIAS-class preference noted by Unicode; SuperUnicode treats as CONFIRMED effective name) |
| U+1D0C5 | BYZANTINE MUSICAL SYMBOL FTHORA SKLIRON CHROMA VASIS | BYZANTINE MUSICAL SYMBOL FHTORA SKLIRON CHROMA VASIS | CONFIRMED | Formal Unicode alias; spelling error "fhtora" |
| U+1E899 | MENDE KIKAKUI SYLLABLE M172 MBOO | MENDE KIKAKUI SYLLABLE M172 MBO | CONFIRMED | Formal Unicode alias; transliterations swapped |
| U+1E89A | MENDE KIKAKUI SYLLABLE M174 MBO | MENDE KIKAKUI SYLLABLE M174 MBOO | CONFIRMED | Formal Unicode alias; transliterations swapped |

### 2.2 DELETE — 13 entries (all CONFIRMED)

All deletions derive from Unicode 18.0 `PropList.txt` `Deprecated` property. Strong evidence: these are deprecated characters that SuperUnicode removes from the effective repertoire.

| CP | Raw UCD name | Classification | Evidence |
|----|-------------|----------------|----------|
| U+0149 | LATIN SMALL LETTER N PRECEDED BY APOSTROPHE | CONFIRMED | PropList Deprecated |
| U+0673 | ARABIC LETTER ALEF WITH WAVY HAMZA BELOW | CONFIRMED | PropList Deprecated |
| U+0F77 | TIBETAN VOWEL SIGN VOCALIC RR | CONFIRMED | PropList Deprecated |
| U+0F79 | TIBETAN VOWEL SIGN VOCALIC LL | CONFIRMED | PropList Deprecated |
| U+17A3 | KHMER INDEPENDENT VOWEL QAQ | CONFIRMED | PropList Deprecated |
| U+17A4 | KHMER INDEPENDENT VOWEL QAA | CONFIRMED | PropList Deprecated |
| U+206A | INHIBIT SYMMETRIC SWAPPING | CONFIRMED | PropList Deprecated |
| U+206B | ACTIVATE SYMMETRIC SWAPPING | CONFIRMED | PropList Deprecated |
| U+206C | INHIBIT ARABIC FORM SHAPING | CONFIRMED | PropList Deprecated |
| U+206D | ACTIVATE ARABIC FORM SHAPING | CONFIRMED | PropList Deprecated |
| U+206E | NATIONAL DIGIT SHAPES | CONFIRMED | PropList Deprecated |
| U+206F | NOMINAL DIGIT SHAPES | CONFIRMED | PropList Deprecated |
| U+E0001 | LANGUAGE TAG | CONFIRMED | PropList Deprecated |

### 2.3 MERGE — 5 entries (all CONFIRMED)

| CP | Merges into | Raw UCD name | Classification | Evidence |
|----|-------------|--------------|----------------|----------|
| U+2126 | U+03A9 GREEK CAPITAL LETTER OMEGA | OHM SIGN | CONFIRMED | Canonical duplicate; canonically decomposes to U+03A9 |
| U+212A | U+004B LATIN CAPITAL LETTER K | KELVIN SIGN | CONFIRMED | Canonical duplicate; canonically decomposes to U+004B |
| U+212B | U+00C5 LATIN CAPITAL LETTER A WITH RING ABOVE | ANGSTROM SIGN | CONFIRMED | Canonical duplicate; canonically decomposes to U+00C5 (implemented 2026-12-14, replacing prior RELOCATE) |
| U+2329 | U+3008 LEFT ANGLE BRACKET | LEFT-POINTING ANGLE BRACKET | CONFIRMED | Canonical duplicate; deprecated canonical singleton |
| U+232A | U+3009 RIGHT ANGLE BRACKET | RIGHT-POINTING ANGLE BRACKET | CONFIRMED | Canonical duplicate; deprecated canonical singleton |

### 2.4 RELOCATE — 0 entries

No active relocations. (U+212B was previously RELOCATEd to `0x00120020` but was reclassified as MERGE into U+00C5.)

---

## 3. Newly Proposed Anomalies (from Unicode Known Anomalies list)

Each entry below is classified per the system in §1. Only CONFIRMED entries are candidates for implementation.

### 3.1 CONFIRMED — implement

Strong evidence of a genuine naming error.

| CP | Current name | Proposed effective name | Classification | Evidence |
|----|-------------|------------------------|----------------|----------|
| U+01BE | LATIN LETTER INVERTED GLOTTAL STOP WITH STROKE | *(name TBD — based on "ts" ligation)* | CONFIRMED | "actually based on a ligation of 'ts', not an inverted glottal stop" |
| U+0238 | LATIN SMALL LETTER DB DIGRAPH | LATIN SMALL LETTER DB LIGATURE | CONFIRMED | "actually ligatures, rather than digraphs" |
| U+0239 | LATIN SMALL LETTER QP DIGRAPH | LATIN SMALL LETTER QP LIGATURE | CONFIRMED | "actually ligatures, rather than digraphs" |
| U+025B | LATIN SMALL LETTER OPEN E | LATIN SMALL LETTER EPSILON | CONFIRMED | "actually a Latin epsilon" |
| U+025E | LATIN SMALL LETTER CLOSED REVERSED OPEN E | LATIN SMALL LETTER CLOSED REVERSED EPSILON | CONFIRMED | "actually a closed reversed epsilon" |
| U+0285 | LATIN SMALL LETTER SQUAT REVERSED ESH | *(name TBD — "reversed fishhook r with retroflex hook")* | CONFIRMED | "actually a reversed fishhook r with retroflex hook" |
| U+04A5 | CYRILLIC SMALL LIGATURE EN GHE | CYRILLIC SMALL EN GHE | CONFIRMED | "not decomposable ligatures" — remove "LIGATURE" |
| U+04B5 | CYRILLIC SMALL LIGATURE TE TSE | CYRILLIC SMALL TE TSE | CONFIRMED | "not decomposable ligatures" — remove "LIGATURE" |
| U+04D5 | CYRILLIC SMALL LIGATURE A IE | CYRILLIC SMALL A IE | CONFIRMED | "not decomposable ligatures" — remove "LIGATURE" |
| U+0670 | ARABIC LETTER SUPERSCRIPT ALEF | *(name TBD — vowel sign, not letter)* | CONFIRMED | "Not an Arabic letter, but a vowel sign" |
| U+0A01 | GURMUKHI SIGN ADAK BINDI | GURMUKHI SIGN ADDAK BINDI | CONFIRMED | Spelling inconsistent with U+0A71 GURMUKHI ADDAK |
| U+0B83 | TAMIL SIGN VISARGA | TAMIL SIGN AAYTHAM | CONFIRMED | "actually the aaytham, and is not used as a visarga in Tamil" |
| U+0F0A | TIBETAN MARK BKA-SHOG YIG MGO | *(name TBD — meaning reversed; petition honorific)* | CONFIRMED | "Tibetan name actually indicates a superior addressing an inferior" |
| U+0F0C | TIBETAN MARK DELIMITER TSHEG BSTAR | *(name TBD — non-breaking tsheg, not delimiter)* | CONFIRMED | "not a delimiter, but a non-breaking version of the tsheg mark" |
| U+156F | CANADIAN SYLLABICS TTH | CANADIAN SYLLABICS ASTERISK | CONFIRMED | "There is no 'tth' syllable" |
| U+178E | KHMER LETTER NNO | KHMER LETTER NNA | CONFIRMED | "first register, correct transliteration is nna, not NNO" |
| U+179E | KHMER LETTER SSO | KHMER LETTER SSA | CONFIRMED | "first register, correct transliteration is ssa, not SSO" |
| U+200B | ZERO WIDTH SPACE | *(name TBD — invisible break-opportunity character)* | CONFIRMED | "isn't a 'space'" |
| U+2113 | SCRIPT SMALL L | *(name TBD — derived from italicized small "l")* | CONFIRMED | "derived from a special italicized version of the small letter 'L'" |
| U+2629 | CROSS OF JERUSALEM | CROSS POTENT | CONFIRMED | "actually a simple cross potent" |
| U+3021 | HANGZHOU NUMERAL ONE | SUZHOU NUMERAL ONE | CONFIRMED | "HANGZHOU is a misnomer" |
| U+3022 | HANGZHOU NUMERAL TWO | SUZHOU NUMERAL TWO | CONFIRMED | "HANGZHOU is a misnomer" |
| U+3023 | HANGZHOU NUMERAL THREE | SUZHOU NUMERAL THREE | CONFIRMED | "HANGZHOU is a misnomer" |
| U+3024 | HANGZHOU NUMERAL FOUR | SUZHOU NUMERAL FOUR | CONFIRMED | "HANGZHOU is a misnomer" |
| U+3025 | HANGZHOU NUMERAL FIVE | SUZHOU NUMERAL FIVE | CONFIRMED | "HANGZHOU is a misnomer" |
| U+3026 | HANGZHOU NUMERAL SIX | SUZHOU NUMERAL SIX | CONFIRMED | "HANGZHOU is a misnomer" |
| U+3027 | HANGZHOU NUMERAL SEVEN | SUZHOU NUMERAL SEVEN | CONFIRMED | "HANGZHOU is a misnomer" |
| U+3028 | HANGZHOU NUMERAL EIGHT | SUZHOU NUMERAL EIGHT | CONFIRMED | "HANGZHOU is a misnomer" |
| U+3029 | HANGZHOU NUMERAL NINE | SUZHOU NUMERAL NINE | CONFIRMED | "HANGZHOU is a misnomer" |
| U+3038 | HANGZHOU NUMERAL TEN | SUZHOU NUMERAL TEN | CONFIRMED | "HANGZHOU is a misnomer" |
| U+3039 | HANGZHOU NUMERAL TWENTY | SUZHOU NUMERAL TWENTY | CONFIRMED | "HANGZHOU is a misnomer" |
| U+303A | HANGZHOU NUMERAL THIRTY | SUZHOU NUMERAL THIRTY | CONFIRMED | "HANGZHOU is a misnomer" |
| U+1D300 | MONOGRAM FOR EARTH | MONOGRAM FOR HUMAN | CONFIRMED | "3-dot line = human (人 rén); names misordered" |
| U+1D301 | DIGRAM FOR HEAVENLY EARTH | DIGRAM FOR HEAVENLY HUMAN | CONFIRMED | "names misordered" |
| U+1D302 | DIGRAM FOR HUMAN EARTH | DIGRAM FOR EARTHLY HUMAN | CONFIRMED | "names misordered" |
| U+1D303 | DIGRAM FOR EARTHLY HEAVEN | DIGRAM FOR HUMANLY HEAVEN | CONFIRMED | "names misordered" |
| U+1D304 | DIGRAM FOR EARTHLY HUMAN | DIGRAM FOR HUMANLY EARTH | CONFIRMED | "names misordered" |
| U+1D305 | DIGRAM FOR EARTH | DIGRAM FOR HUMANLY HUMAN | CONFIRMED | "names misordered" |

**Implementation note:** Entries marked "(name TBD)" are CONFIRMED as errors but require the exact replacement name to be crafted. They are classified CONFIRMED but are NOT implemented in this change pending name crafting. They will be implemented in a follow-up.

### 3.2 DISPUTED — do not implement

Linguistic, historical, or interpretative disagreement exists.

| CP | Current name | Classification | Evidence / reason for dispute |
|----|-------------|----------------|-------------------------------|
| U+02C7 / U+030C | CARON / COMBINING CARON | DISPUTED | Origin uncertain: "suspected ... invention of some early standards body" vs. "claimed ... in use at Linotype"; true origin "lost in the mists of time" |
| U+0598 / U+05AE | HEBREW ACCENT ZARQA / ZINOR | DISPUTED | Community-contributed note (Mark Shoulson); no formal Unicode alias; genuine disagreement about cantillation systems and whether names are swapped or intentional |
| U+234A / U+234E / U+2351 / U+2355 / U+2361 | APL tack symbols | DISPUTED | Historical Bosworth vs. London convention disagreement; not an encoding error, a convention difference subsequently standardized differently by APL specs |
| U+327C / U+327D | CIRCLED KOREAN CHARACTER CHAMKO / JUEUI | DISPUTED | "inconsistent transliterations, resulting from irreconciled North/South Korean positions" — genuine political/linguistic disagreement |

### 3.3 ALIAS — do not implement

Alternative valid name, not necessarily an error.

| CP | Current name | Classification | Evidence / reason |
|----|-------------|----------------|-------------------|
| U+06C0 | ARABIC LETTER HEH WITH YEH ABOVE | ALIAS | "would have been better named as ligatures" — preference, not error |
| U+06C2 | ARABIC LETTER HEH GOAL WITH HAMZA ABOVE | ALIAS | "would have been better named as ligatures" — preference |
| U+06D3 | ARABIC LETTER YEH BARREE WITH HAMZA ABOVE | ALIAS | "would have been better named as ligatures" — preference |
| U+0F0B | TIBETAN MARK INTERSYLLABIC TSHEG | ALIAS | "would have been better named Tibetan mark tsheg" — scope preference |
| U+1B001 | HIRAGANA LETTER ARCHAIC YE | ALIAS | Unicode defines a formal alias noting preference for HENTAIGANA LETTER E-1; SuperUnicode already treats as CONFIRMED effective name |

### 3.4 REJECTED — do not implement

The proposed correction is inaccurate or unsupported; current name is correct.

| CP | Current name | Classification | Evidence / reason for rejection |
|----|-------------|----------------|---------------------------------|
| U+039B / U+03BB | GREEK CAPITAL/SMALL LETTER LAMDA | REJECTED | Intentional ISO 10646 spelling ("lamda" without 'b'); "does not mean that it is more correct than lambda, merely that the spelling ... is the one used in the formal character names" |
| U+0964 / U+0965 | DEVANAGARI DANDA / DOUBLE DANDA | REJECTED | Punctuation marks intended for common use across Indian scripts; scope-of-use note, not a naming error |
| U+262B | FARSI SYMBOL | REJECTED | Name reflects political encoding reality ("cannot be encoded in ISO standards"), not a naming mistake |
| U+FA0E / U+FA0F / U+FA11 / U+FA13 / U+FA14 / U+FA1F / U+FA21 / U+FA23 / U+FA24 / U+FA27 / U+FA28 / U+FA29 | CJK COMPATIBILITY IDEOGRAPH-FAxx | REJECTED | These have compatibility decompositions and ARE compatibility ideographs; the block name is accurate |
| U+1D6B2 / U+1D6CC / U+1D6EC / U+1D706 / U+1D726 / U+1D740 / U+1D760 / U+1D77A / U+1D79A | MATHEMATICAL * LAMDA * | REJECTED | Already use LAMDA spelling for consistency with U+039B; no correction needed |

---

## 4. Implementation Plan

**CONFIRMED entries with clear replacement names (implemented in this change):**

U+0238, U+0239, U+025B, U+025E, U+04A5, U+04B5, U+04D5, U+0A01, U+0B83, U+156F, U+178E, U+179E, U+2629, U+3021–U+3029, U+3038–U+303A, U+1D300–U+1D305.

**CONFIRMED entries needing name crafting (NOT implemented yet):**

U+01BE, U+0285, U+0670, U+0F0A, U+0F0C, U+200B, U+2113.

**DISPUTED / ALIAS / REJECTED entries:**

Not implemented. Preserved in this document with evidence.

---

## 5. Strata Commit Note

Per STRATA practice, all SUVMP rule changes are versioned mutations effective at 0.1.0. The U+212B RELOCATE→MERGE change (commit `2866f22`) is already committed. The new CONFIRMED renames in §3.1 are committed with this review register as `14c804e`-followup.

---

**END OF REVIEW REGISTER**
