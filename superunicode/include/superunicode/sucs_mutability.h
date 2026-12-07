#ifndef SUPERUNICODE_SUCS_MUTABILITY_H
#define SUPERUNICODE_SUCS_MUTABILITY_H

#include "sucs_types.h"
#include "sucs_compat.h"
#include "sucs_ucd_names.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================
 * SuperUnicode Versioned Mutability Policy (SUVMP)
 *
 * The explicit antithesis of the Unicode Stability Policy.
 *
 * Where Unicode freezes character names, assignments, and existence forever
 * even when a name is misspelled, factually wrong, misrepresentative, or
 * deprecated, SuperUnicode rejects eternal immutability in favor of
 * version-controlled truth:
 *
 *   1. No Stability Policy: no codepoint, name, or allocation is guaranteed
 *      to stay frozen across SuperUnicode versions.
 *   2. Version-Controlled Allocations: every allocation and rectification is
 *      strictly scoped by an explicit SuperUnicode version (major.minor.patch).
 *   3. Rename, Relocate, or Delete:
 *        - If a character's name is wrong or does not accurately represent
 *          the character it is supposed to represent, rename it or relocate it.
 *        - If a character is deprecated or superseded, delete it (freeing the
 *          slot for future versioned allocation) or relocate it.
 *
 * Freestanding C99, zero dynamic allocation.
 * ======================================================================== */

#define SUCS_MUTABILITY_POLICY_NAME          "SuperUnicode Versioned Mutability Policy"
#define SUCS_MUTABILITY_POLICY_ACRONYM       "SUVMP"
#define SUCS_MUTABILITY_POLICY_ANTITHESIS_OF "Unicode Stability Policy"

/* Packed version identifier: 0x00MMmmPP (8 bits major/minor/patch each) */
typedef uint32_t sucs_version_t;

#define SUCS_VERSION_PACK(maj, min, patch) \
    ((sucs_version_t)( \
        (((uint32_t)(maj) & 0xFFu) << 16) | \
        (((uint32_t)(min) & 0xFFu) << 8)  | \
        ((uint32_t)(patch) & 0xFFu)))

#define SUCS_VERSION_MAJOR(v) ((uint8_t)(((v) >> 16) & 0xFFu))
#define SUCS_VERSION_MINOR(v) ((uint8_t)(((v) >> 8) & 0xFFu))
#define SUCS_VERSION_PATCH(v) ((uint8_t)((v) & 0xFFu))

#define SUCS_VERSION_0_1_0   SUCS_VERSION_PACK(0u, 1u, 0u)
#define SUCS_VERSION_CURRENT SUCS_VERSION_0_1_0

/* Maximum number of relocation/rename hops resolved per query */
#define SUCS_SUVMP_MAX_CHAIN_DEPTH 32u

/* Status codes returned by registry mutator functions */
typedef enum {
    SUCS_SUVMP_OK                   =  0,
    SUCS_SUVMP_ERR_NULL             = -1,
    SUCS_SUVMP_ERR_FULL             = -2,
    SUCS_SUVMP_ERR_INVALID_CP       = -3,
    SUCS_SUVMP_ERR_INVALID_ARG      = -4,
    SUCS_SUVMP_ERR_TRAP_OR_SENTINEL = -5
} sucs_suvmp_err_t;

/* Versioned rectification / allocation action */
typedef enum {
    SUCS_SUVMP_ACTION_ALLOCATE = 0, /* Assign or reclaim target_cp with name */
    SUCS_SUVMP_ACTION_RENAME   = 1, /* Rename source_cp in place             */
    SUCS_SUVMP_ACTION_RELOCATE = 2, /* Move source_cp -> target_cp           */
    SUCS_SUVMP_ACTION_DELETE   = 3  /* Unallocate/delete source_cp           */
} sucs_suvmp_action_t;

/* Cause justifying a mutation under SUVMP */
typedef enum {
    SUCS_SUVMP_REASON_NONE              = 0,
    SUCS_SUVMP_REASON_WRONG_NAME        = 1, /* Typo or factual error in name */
    SUCS_SUVMP_REASON_MISREPRESENTATIVE = 2, /* Name misrepresents the char   */
    SUCS_SUVMP_REASON_DEPRECATED        = 3, /* Character is deprecated       */
    SUCS_SUVMP_REASON_VERSIONED_ALLOC   = 4, /* Version-gated SU allocation   */
    SUCS_SUVMP_REASON_REORGANIZED       = 5  /* Moved to a proper plane/block */
} sucs_suvmp_reason_t;

/* Effective state of a codepoint at a queried SuperUnicode version */
typedef enum {
    SUCS_SUVMP_STATE_UNALLOCATED    = 0,
    SUCS_SUVMP_STATE_ACTIVE         = 1,
    SUCS_SUVMP_STATE_RENAMED        = 2,
    SUCS_SUVMP_STATE_RELOCATED_TO   = 3,
    SUCS_SUVMP_STATE_RELOCATED_FROM = 4,
    SUCS_SUVMP_STATE_DELETED        = 5
} sucs_suvmp_state_t;

/* Single version-controlled policy rule */
typedef struct {
    sucs_version_t      effective_version;
    sucs_suvmp_action_t action;
    sucs_suvmp_reason_t reason;
    sucs_char_t         source_cp;
    sucs_char_t         target_cp;
    const char         *name;
} sucs_suvmp_rule_t;

/* Detailed resolution record for a codepoint at a specific SU version */
typedef struct {
    sucs_suvmp_state_t  state;
    sucs_suvmp_reason_t reason;
    sucs_version_t      queried_version;
    sucs_version_t      mutated_in_version;
    sucs_char_t         queried_cp;
    sucs_char_t         origin_cp;
    sucs_char_t         redirect_cp;
    const char         *name;
    uint16_t            name_length;
} sucs_suvmp_resolution_t;

/* Caller-owned (or static) rule registry */
typedef struct {
    sucs_suvmp_rule_t *rules;
    size_t             count;
    size_t             capacity;
    bool               include_ucd_baseline;
} sucs_suvmp_registry_t;

/* ========================================================================
 * Policy Metadata Helpers
 * ======================================================================== */

const char *sucs_suvmp_policy_name(void);
const char *sucs_suvmp_policy_acronym(void);
const char *sucs_suvmp_reason_name(sucs_suvmp_reason_t reason);
const char *sucs_suvmp_action_name(sucs_suvmp_action_t action);
const char *sucs_suvmp_state_name(sucs_suvmp_state_t state);

/* ========================================================================
 * Registry Initialization & Versioned Mutations
 * ======================================================================== */

/**
 * Returns the read-only default SuperUnicode SUVMP registry containing the
 * built-in versioned rectifications and native SU allocations.
 */
const sucs_suvmp_registry_t *sucs_suvmp_default_registry(void);

/**
 * Initializes a caller-backed SUVMP registry with zero dynamic allocation.
 */
int sucs_suvmp_registry_init(sucs_suvmp_registry_t *reg,
                             sucs_suvmp_rule_t     *buffer,
                             size_t                 capacity,
                             bool                   include_ucd_baseline);

/**
 * Inserts a rule into the registry, kept sorted by effective_version.
 */
int sucs_suvmp_add_rule(sucs_suvmp_registry_t   *reg,
                        const sucs_suvmp_rule_t *rule);

/**
 * Allocates (or reclaims) a codepoint at a specific version.
 */
int sucs_suvmp_allocate(sucs_suvmp_registry_t *reg,
                        sucs_version_t         version,
                        sucs_char_t            cp,
                        const char            *name);

/**
 * Renames a character in place starting at effective version.
 */
int sucs_suvmp_rename(sucs_suvmp_registry_t *reg,
                      sucs_version_t         version,
                      sucs_char_t            cp,
                      const char            *new_name,
                      sucs_suvmp_reason_t    reason);

/**
 * Relocates a character from old_cp to new_cp starting at effective version.
 * If new_name is non-NULL, the character is also renamed upon relocation;
 * if new_name is NULL, its pre-relocation name is preserved.
 */
int sucs_suvmp_relocate(sucs_suvmp_registry_t *reg,
                        sucs_version_t         version,
                        sucs_char_t            old_cp,
                        sucs_char_t            new_cp,
                        const char            *new_name,
                        sucs_suvmp_reason_t    reason);

/**
 * Deletes (unallocates) a character starting at effective version.
 */
int sucs_suvmp_delete(sucs_suvmp_registry_t *reg,
                      sucs_version_t         version,
                      sucs_char_t            cp,
                      sucs_suvmp_reason_t    reason);

/* ========================================================================
 * Version-Controlled Resolution & Lookup API
 *
 * Passing reg == NULL uses sucs_suvmp_default_registry().
 * ======================================================================== */

/**
 * Resolves the complete SUVMP state of cp at the specified SU version.
 */
bool sucs_suvmp_resolve(const sucs_suvmp_registry_t *reg,
                        sucs_version_t               version,
                        sucs_char_t                  cp,
                        sucs_suvmp_resolution_t     *out_res);

/**
 * Returns the effective name slice (not guaranteed NUL-terminated when backed
 * by the packed UCD pool) and writes its byte length to *out_len if non-NULL.
 * Returns NULL if cp is unallocated, deleted, or relocated away at version.
 */
const char *sucs_suvmp_get_name(const sucs_suvmp_registry_t *reg,
                                sucs_version_t               version,
                                sucs_char_t                  cp,
                                uint16_t                    *out_len);

/**
 * Copies the effective name at the specified version into out_buf as a
 * NUL-terminated string. Returns bytes copied, or 0 if unavailable/too small.
 */
uint16_t sucs_suvmp_get_name_copy(const sucs_suvmp_registry_t *reg,
                                  sucs_version_t               version,
                                  sucs_char_t                  cp,
                                  char                        *out_buf,
                                  uint16_t                     buf_size);

/**
 * Returns true iff cp holds an active character at the specified SU version.
 */
bool sucs_suvmp_is_allocated(const sucs_suvmp_registry_t *reg,
                             sucs_version_t               version,
                             sucs_char_t                  cp);

/**
 * Follows any relocation chain from cp up to the specified SU version.
 * Returns the active destination codepoint (or cp itself if unmoved), or
 * SUCS_INVALID_CODEPOINT if deleted or unallocated.
 */
sucs_char_t sucs_suvmp_follow_relocation(const sucs_suvmp_registry_t *reg,
                                         sucs_version_t               version,
                                         sucs_char_t                  cp);

#ifdef __cplusplus
}
#endif

#endif /* SUPERUNICODE_SUCS_MUTABILITY_H */
