#ifndef SUTS_SUTS_SLDF_COLLATION_H
#define SUTS_SUTS_SLDF_COLLATION_H

/* SUTS-003 Phase 5 — CLDR Part 5 Collation.
 * SLDF XML → sldf-xmlc → immutable C locale collation settings.
 * Collation ordering itself is SUTS-001 SUCA; no XML/files/allocation. */
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "suts/suts_sldf.h"
#include "suts/suts_suca.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SUTS_SLDF_COLLATION_VERSION_MAJOR 1
#define SUTS_SLDF_COLLATION_VERSION_MINOR 0
#define SUTS_SLDF_COLLATION_VERSION_PATCH 0

typedef enum {
    SUTS_SLDF_COLLATION_STRENGTH_PRIMARY = 1,
    SUTS_SLDF_COLLATION_STRENGTH_SECONDARY = 2,
    SUTS_SLDF_COLLATION_STRENGTH_TERTIARY = 3,
    SUTS_SLDF_COLLATION_STRENGTH_QUATERNARY = 4,
    SUTS_SLDF_COLLATION_STRENGTH_IDENTICAL = 5
} sldf_collation_strength_t;

typedef enum {
    SUTS_SLDF_COLLATION_ALTERNATE_NON_IGNORABLE = 0,
    SUTS_SLDF_COLLATION_ALTERNATE_SHIFTED = 1,
    SUTS_SLDF_COLLATION_ALTERNATE_BLANKED = 2,
    SUTS_SLDF_COLLATION_ALTERNATE_SHIFT_TRIMMED = 3
} sldf_collation_alternate_t;

typedef enum {
    SUTS_SLDF_COLLATION_CASE_LOWER_FIRST = 0,
    SUTS_SLDF_COLLATION_CASE_UPPER_FIRST = 1
} sldf_collation_case_first_t;

typedef struct {
    const char* tag;
    const char* type;          /* standard, phonebook, search, ... */
    uint8_t     strength;      /* sldf_collation_strength_t */
    uint8_t     backwards;     /* French backward secondary */
    uint8_t     normalization; /* NFD */
    uint8_t     case_first;    /* sldf_collation_case_first_t */
    uint8_t     numeric;       /* recorded; SUCA numeric extension deferred */
    uint8_t     alternate;     /* sldf_collation_alternate_t */
    uint8_t     has_strength; uint8_t has_backwards; uint8_t has_normalization;
    uint8_t     has_case_first; uint8_t has_numeric; uint8_t has_alternate;
    const char* reorder;       /* recorded; no reorder-group application */
    const char* rules;         /* raw CLDR rules recorded; not evaluated */
} sldf_collation_record_t;

const char* sldf_collation_version_string(void);
const char* sldf_collation_data_version(void);
const char* sldf_collation_schema_version(void);

size_t sldf_collation_registry_count(void);
const sldf_collation_record_t* sldf_collation_record_at(size_t index);
const sldf_collation_record_t* sldf_collation_record(
    const char* locale, const char* type); /* inherited effective record */
const sldf_collation_record_t* sldf_collation_record_exact(
    const char* tag, const char* type);

/* Build caller-owned SUCA key. `scratch` capacity `scratch_cap` `suts_suca_weight_t`
 * slots; no heap. `key->data=scratch`, key->capacity=scratch_cap. */
suts_sldf_status_t sldf_collation_key(
    const char* locale, const char* type,
    const sucs_ex_char_t* text, size_t text_len,
    suts_suca_weight_t* scratch, size_t scratch_cap,
    suts_suca_key_t* key); /* key->length output */

suts_sldf_status_t sldf_collation_compare(
    const char* locale, const char* type,
    const sucs_ex_char_t* a, size_t an,
    const sucs_ex_char_t* b, size_t bn, int* result);

/* Effective inherited SUCA options for locale+type (same resolution as
 * key/compare), plus the inherited numeric flag when `numeric_out` is
 * non-NULL. Returns INVALID_ARG for NULL locale/options. */
suts_sldf_status_t sldf_collation_options(
    const char* locale, const char* type,
    suts_suca_options_t* out_options, uint8_t* numeric_out);

suts_sldf_status_t sldf_collation_registry_validate(void);

#ifdef __cplusplus
}
#endif
#endif
