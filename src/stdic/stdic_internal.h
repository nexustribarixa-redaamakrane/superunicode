/* SUStdIClib — internal helpers (not public API).
 *
 * Freestanding C99: no libc string routines are used anywhere in the
 * library, mirroring the SUAS/SUTS modules. These helpers are the only
 * string primitives the implementations rely on. */

#ifndef STDIC_INTERNAL_H
#define STDIC_INTERNAL_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#include "stdic/stdic_types.h"

static inline size_t stdic__ascii_len(const char* s)
{
    size_t n = 0;
    if (s) { while (s[n] != '\0') n++; }
    return n;
}

/* ASCII case-insensitive equality of two NUL-terminated strings. */
static inline bool stdic__ascii_ieq(const char* a, const char* b)
{
    size_t i = 0;
    if (!a || !b) return false;
    for (;;) {
        char ca = a[i], cb = b[i];
        if (ca >= 'A' && ca <= 'Z') ca = (char)(ca - 'A' + 'a');
        if (cb >= 'A' && cb <= 'Z') cb = (char)(cb - 'A' + 'a');
        if (ca != cb) return false;
        if (ca == '\0') return true;
        i++;
    }
}

/* True when `locale`'s language subtag is "tr" or "az" (the two locales
 * with tailored i/I casing deployed in 0.1.0). NULL/"root"/unknown -> false.
 * The language subtag ends at the first '-' or '_' or end of string. */
static inline bool stdic__locale_is_turkic(const char* locale)
{
    char lang[4];
    size_t i = 0;
    if (!locale) return false;
    while (locale[i] != '\0' && locale[i] != '-' && locale[i] != '_') {
        if (i < sizeof(lang) - 1u) {
            char c = locale[i];
            if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
            lang[i] = c;
        }
        i++;
    }
    if (i != 2u) return false;
    lang[2] = '\0';
    return (lang[0] == 't' && lang[1] == 'r') ||
           (lang[0] == 'a' && lang[1] == 'z');
}

#endif /* STDIC_INTERNAL_H */
