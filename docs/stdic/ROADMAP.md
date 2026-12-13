# SUStdIClib (SuperUnicode 0.1.0) Roadmap

**Status:** 0.1.0 - Implemented (natural languages only)
**Scope:** SuperUnicode ICU counterpart integration layer for SuperUnicode 0.1.0
**Applies To:** SuperUnicode 0.1.0 natural-language text processing
**Last Updated:** 2026-12-13

This document distinguishes what SUStdIClib implements in 0.1.0 from what is explicitly unsupported or deferred. It does not claim conformance beyond the listed capabilities.

## Implemented in 0.1.0

- Identity, status codes, and Turkic locale detection.
- Character classification and simple (1:1) case mapping.
- Full case folding with multi-codepoint mappings (e.g. ß → SS, İ → i + U+0307).
- Locale-sensitive case conversion (Turkish/Azerbaijani i/I rules).
- String operations: equality, comparison, find, trim, reverse, case transforms, letter/digit counting.
- Locale handling: parse/canonicalize, language/script/territory extraction, best match, fallback chain, maximize/minimize, display names.
- Normalization: NFC, NFD, NFKC, NFKD via SUCF.
- Break iteration: grapheme, word, sentence, and line breaks.
- Collation: compare, equal, key, and sort via SLDF collation records and SUCA.
- Encoding interchange: SUTF-8 and vSUTF regimes only; text is `sucs_ex_char_t` codepoint arrays.
- Numbers, dates, regex, bidi, and resources via SLDF Numbers/Dates/MessageFormat, SRE, and SDF.
- Transliteration: caller-supplied rules only (longest match, optional reverse).

## Explicit unsupported gaps in 0.1.0

- Locale-tailored segmentation is not implemented; locale is validated but not used to tailor rules.
- Named time zones are not implemented.
- Built-in transliteration tables are not implemented; transliteration rules are caller-supplied.
- Conlang support is not implemented.

## Planned for 0.2.0

- Conlang registration, custom orthographies, conlang collation and transliteration.
- Built-in transliteration datasets.
- Locale-tailored segmentation and break iteration.
- Named time zone support.
- cL10n (constructed language localization) architectural domain.
- nG10n (neography localization) architectural domain.
- SUSICL4*4* multi-language, multi-environment variants (C/Java/Rust × Userspace/Kernel/Non-SuperUnicode).
