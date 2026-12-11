#ifndef SUTS_SUTS_SLDF_PERSON_NAMES_H
#define SUTS_SUTS_SLDF_PERSON_NAMES_H

/* SUTS-003 Phase 8 — generated immutable CLDR-style PersonNames + rendering.
 * Freestanding C99; no XML/files/heap; SuperUnicode output. */
#include <stddef.h>
#include <stdint.h>
#include "suts/suts_sldf.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SUTS_SLDF_PERSON_NAMES_VERSION_MAJOR 1
#define SUTS_SLDF_PERSON_NAMES_VERSION_MINOR 0
#define SUTS_SLDF_PERSON_NAMES_VERSION_PATCH 0

typedef enum { SLDF_PERSON_ORDER_GIVEN_FIRST=0, SLDF_PERSON_ORDER_SURNAME_FIRST=1 } sldf_person_name_order_t;
typedef enum { SLDF_PERSON_LENGTH_LONG=0, SLDF_PERSON_LENGTH_MEDIUM=1, SLDF_PERSON_LENGTH_SHORT=2 } sldf_person_name_length_t;
typedef enum { SLDF_PERSON_USAGE_REFERRING=0, SLDF_PERSON_USAGE_ADDRESSING=1, SLDF_PERSON_USAGE_MONOGRAM=2 } sldf_person_name_usage_t;
typedef enum { SLDF_PERSON_FORMALITY_FORMAL=0, SLDF_PERSON_FORMALITY_INFORMAL=1 } sldf_person_name_formality_t;

typedef struct {
    const sucs_ex_char_t* value;
    size_t length;
} sldf_person_name_value_t;

typedef struct {
    sldf_person_name_value_t title;
    sldf_person_name_value_t given;
    sldf_person_name_value_t given2;
    sldf_person_name_value_t surname;
    sldf_person_name_value_t surname2;
    sldf_person_name_value_t generation;
    sldf_person_name_value_t credentials;
    sldf_person_name_value_t given_informal;
    sldf_person_name_value_t surname_prefix;
    sldf_person_name_value_t surname_core;
} sldf_person_name_fields_t;

typedef struct {
    const char* tag;
    uint8_t order;
    uint8_t length;
    uint8_t usage;
    uint8_t formality;
    const char* pattern;
} sldf_person_name_record_t;

const char* sldf_person_names_version_string(void);
const char* sldf_person_names_data_version(void);
const char* sldf_person_names_schema_version(void);

size_t sldf_person_name_registry_count(void);
const sldf_person_name_record_t* sldf_person_name_record_at(size_t index);
const sldf_person_name_record_t* sldf_person_name_record_exact(
    const char* tag, sldf_person_name_order_t order, sldf_person_name_length_t length,
    sldf_person_name_usage_t usage, sldf_person_name_formality_t formality);
const sldf_person_name_record_t* sldf_person_name_record(
    const char* locale, sldf_person_name_order_t order, sldf_person_name_length_t length,
    sldf_person_name_usage_t usage, sldf_person_name_formality_t formality);

/* `order`/`length`/`usage`/`formality` match generated CLDR dimensions.
 * Unspecified `fields` members are empty. `out_len` receives output length;
 * no NUL terminator is appended. On OVERFLOW no truncated result is returned. */
suts_sldf_status_t sldf_person_name_format(
    const char* locale,
    const sldf_person_name_fields_t* fields,
    sldf_person_name_order_t order,
    sldf_person_name_length_t length,
    sldf_person_name_usage_t usage,
    sldf_person_name_formality_t formality,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);

suts_sldf_status_t sldf_person_name_registry_validate(void);

#ifdef __cplusplus
}
#endif
#endif
