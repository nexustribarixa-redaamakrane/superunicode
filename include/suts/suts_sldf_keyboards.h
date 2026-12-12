#ifndef SUTS_SUTS_SLDF_KEYBOARDS_H
#define SUTS_SUTS_SLDF_KEYBOARDS_H

/* SUTS-003 Phase 7 — generated immutable keyboard registration + key output.
 * Freestanding C99; SuperUnicode output; no XML/files/heap at runtime. */
#include <stddef.h>
#include <stdint.h>
#include "suts/suts_sldf.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SUTS_SLDF_KEYBOARDS_VERSION_MAJOR 1
#define SUTS_SLDF_KEYBOARDS_VERSION_MINOR 0
#define SUTS_SLDF_KEYBOARDS_VERSION_PATCH 0
#define SUTS_SLDF_KEYBOARD_MAX_TAG_LEN 63U
#define SUTS_SLDF_KEYBOARD_MAX_ID_LEN 63U
#define SUTS_SLDF_KEYBOARD_MAX_KEY_LEN 31U
#define SUTS_SLDF_KEYBOARD_MAX_LAYER_LEN 31U

typedef struct {
    const char* tag;
    const char* keyboard;
} sldf_keyboard_record_t;

typedef struct {
    const char* tag;
    const char* keyboard;
    const char* layer;
    const char* key;
    const sucs_ex_char_t* output;
    size_t output_length;
} sldf_keyboard_mapping_t;

const char* sldf_keyboards_version_string(void);
const char* sldf_keyboards_data_version(void);
const char* sldf_keyboards_schema_version(void);

size_t sldf_keyboard_registry_count(void);
const sldf_keyboard_record_t* sldf_keyboard_record_at(size_t index);
const sldf_keyboard_record_t* sldf_keyboard_record_exact(const char* tag, const char* keyboard);
const sldf_keyboard_record_t* sldf_keyboard_record(const char* locale, const char* keyboard);

size_t sldf_keyboard_mapping_count(void);
const sldf_keyboard_mapping_t* sldf_keyboard_mapping_at(size_t index);
const sldf_keyboard_mapping_t* sldf_keyboard_mapping_exact(
    const char* tag, const char* keyboard, const char* layer, const char* key);

/* `keyboard` defaults to `standard`, `layer` defaults to `base`.
 * `key` names a physical/virtual key (`a`, `space`, `enter`, ...), not output.
 * On success `out_len` receives output length; no NUL is appended. `cap` must
 * include only caller space for output, no implicit terminator. */
suts_sldf_status_t sldf_keyboard_press(
    const char* locale, const char* keyboard, const char* layer, const char* key,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);

typedef struct {
    const char* tag;
    const char* keyboard;
    const sucs_ex_char_t* from;
    size_t from_length;
    const sucs_ex_char_t* to;
    size_t to_length;
} sldf_keyboard_transform_t;

size_t sldf_keyboard_transform_count(void);
const sldf_keyboard_transform_t* sldf_keyboard_transform_at(size_t index);

/* Apply generated unconditional replacement transforms for the locale chain
 * (root first) to `text`. No context/before/after matching. Intermediate
 * text is bounded (OVERFLOW beyond the transform buffer); caller `cap`
 * counts output units with no NUL reservation. On error `out`/`out_len`
 * are unchanged. Returns OK/INVALID_ARG/BAD_TAG/NOT_FOUND/OVERFLOW. */
suts_sldf_status_t sldf_keyboard_transform(
    const char* locale, const char* keyboard,
    const sucs_ex_char_t* text, size_t text_len,
    sucs_ex_char_t* out, size_t cap, size_t* out_len);

suts_sldf_status_t sldf_keyboard_registry_validate(void);

#ifdef __cplusplus
}
#endif
#endif
