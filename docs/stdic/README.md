# SUStdIClib (SuperUnicode 0.1.0)

**Status:** 0.1.0 - Implemented (natural languages only)
**Scope:** SuperUnicode ICU counterpart integration layer
**Applies To:** SuperUnicode 0.1.0 natural-language text processing
**Last Updated:** 2026-12-13

This page lists the public headers of SUStdIClib and what each provides in 0.1.0. Conlang support is planned for 0.2.0 and is not part of 0.1.0. For unsupported capabilities and the 0.2.0 roadmap, see [ROADMAP.md](ROADMAP.md).

| Header | Provides | Status |
| --- | --- | --- |
| `stdic.h` | Umbrella header including every module | Implemented |
| `stdic_types.h` | Status codes, version strings, core types | Implemented |
| `stdic_char.h` | Character classification, simple (1:1) case mapping, full multi-codepoint case folding | Implemented; full case folding and multi-codepoint mappings are provided via `_full` variants |
| `stdic_string.h` | Length-bounded string operations | Implemented |
| `stdic_locale.h` | Locale identification, canonicalization, fallback, minimize, display names | Implemented; locale-tailored segmentation is not |
| `stdic_normalization.h` | NFC/NFD/NFKC/NFKD normalization | Implemented via SUCF |
| `stdic_break.h` | Grapheme, word, sentence, and line break iteration | Implemented |
| `stdic_collation.h` | Locale-sensitive collation | Implemented via SLDF collation records and SUCA |
| `stdic_encoding.h` | SUTF-8 and vSUTF encoding interchange | Implemented; no UTF-8 |
| `stdic_number.h` | Localized number formatting and parsing | Implemented via SLDF Numbers |
| `stdic_datetime.h` | Localized date/time formatting and calendar arithmetic | Implemented via SLDF Dates |
| `stdic_regex.h` | Regular expressions via SRE | Implemented |
| `stdic_bidi.h` | Bidirectional text resolution via SDF | Implemented over the 31-bit Base SUCS domain |
| `stdic_transliteration.h` | Rule-based transliteration mechanism | Implemented; no built-in tables |
| `stdic_resource.h` | Localized resource lookup and formatting via SLDF MessageFormat | Implemented |
