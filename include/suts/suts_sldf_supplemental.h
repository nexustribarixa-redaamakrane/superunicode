#ifndef SUTS_SUTS_SLDF_SUPPLEMENTAL_H
#define SUTS_SUTS_SLDF_SUPPLEMENTAL_H

/* SUTS-003 Phase 6 — Supplemental data. CLDR supplemental likelySubtags,
 * generated offline into immutable C. Freestanding C99; no XML/files/heap. */
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "suts/suts_sldf.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SUTS_SLDF_SUPPLEMENTAL_VERSION_MAJOR 1
#define SUTS_SLDF_SUPPLEMENTAL_VERSION_MINOR 0
#define SUTS_SLDF_SUPPLEMENTAL_VERSION_PATCH 0
#define SUTS_SLDF_SUPPLEMENTAL_MAX_TAG_LEN 63U

typedef struct { const char* from; const char* to; } sldf_likely_subtag_t;

const char* sldf_supplemental_version_string(void);
const char* sldf_supplemental_data_version(void);
const char* sldf_supplemental_schema_version(void);
size_t sldf_supplemental_likely_subtag_count(void);
const sldf_likely_subtag_t* sldf_supplemental_likely_subtag_at(size_t index);
const sldf_likely_subtag_t* sldf_supplemental_likely_subtag_exact(const char* from);

/* CLDR-style Likely Subtags matching: canonical case + `_`→`-`, exact
 * `from`, truncation of variants/territory/script, language + script,
 * language + territory, language, then `und`. `out` receives canonical target.
 * Returns OVERFLOW, INVALID_ARG, BAD_TAG, or NOT_FOUND. */
suts_sldf_status_t sldf_supplemental_likely_subtags(
    const char* tag, char* out, size_t cap);

suts_sldf_status_t sldf_supplemental_registry_validate(void);

#ifdef __cplusplus
}
#endif
#endif
