#ifndef SUTS_SUTS_SLDF_MESSAGEFORMAT_H
#define SUTS_SUTS_SLDF_MESSAGEFORMAT_H

/* SUTS-003 Phase 9 — generated MessageFormat registry + rendering.
 * Freestanding C99; immutable generated data; no XML/files/heap. */
#include <stddef.h>
#include <stdint.h>
#include "suts/suts_sldf.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SUTS_SLDF_MESSAGEFORMAT_VERSION_MAJOR 1
#define SUTS_SLDF_MESSAGEFORMAT_VERSION_MINOR 0
#define SUTS_SLDF_MESSAGEFORMAT_VERSION_PATCH 0
#define SUTS_SLDF_MESSAGEFORMAT_MAX_TAG_LEN 63U
#define SUTS_SLDF_MESSAGEFORMAT_MAX_ID_LEN 63U
#define SUTS_SLDF_MESSAGEFORMAT_MAX_ARG_LEN 63U

typedef struct {
    const char* tag;
    const char* id;
    const char* pattern;
} sldf_messageformat_record_t;

typedef struct {
    const char* name;
    const sucs_ex_char_t* value;
    size_t value_length;
} sldf_messageformat_arg_t;

const char* sldf_messageformat_version_string(void);
const char* sldf_messageformat_data_version(void);
const char* sldf_messageformat_schema_version(void);

size_t sldf_messageformat_registry_count(void);
const sldf_messageformat_record_t* sldf_messageformat_record_at(size_t index);
const sldf_messageformat_record_t* sldf_messageformat_record_exact(const char* tag,const char* id);
const sldf_messageformat_record_t* sldf_messageformat_record(const char* locale,const char* id);

/* `args` supplies named SuperUnicode values. `id` names generated message.
 * `out_len` receives output length; no NUL terminator is appended. `cap` counts
 * SuperUnicode output units only. On error output + `out_len` are unchanged. */
suts_sldf_status_t sldf_messageformat_format(
    const char* locale,const char* id,
    const sldf_messageformat_arg_t* args,size_t arg_count,
    sucs_ex_char_t* out,size_t cap,size_t* out_len);

suts_sldf_status_t sldf_messageformat_registry_validate(void);

#ifdef __cplusplus
}
#endif
#endif
