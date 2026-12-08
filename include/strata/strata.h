#ifndef STRATA_STRATA_H
#define STRATA_STRATA_H

/* SUAS-023 - STRATA: SuperUnicode Character Version Control System
 *
 * STRATA is to the SuperUnicode character repertoire what Git is to
 * source code: commits, branches, tags, checkout, log, diff, merge,
 * status, reset and revert — adapted to character data instead of files.
 *
 * Responsibilities are deliberately separated:
 *   - STRATA manages revision history: revisions, branches, tags,
 *     ancestry, comparisons and merge integration.
 *   - SUVMP (sucs_mutability.h) defines and records character-level
 *     mutations (allocate / rename / relocate / delete / merge) and
 *     resolves a codepoint's name/state at a version.
 *
 * STRATA stores changes, not a second copy of the repertoire: the state
 * at a revision is SUVMP resolution over the UCD baseline plus every
 * change on that revision's ancestry. Historical queries always resolve
 * against the requested revision — never silently against the latest
 * database.
 *
 * Memory contract (read this before using the API):
 *   - Every store is caller-provided, fixed-capacity storage. STRATA never
 *     allocates (no malloc/calloc/realloc/free) and performs no file I/O.
 *   - Revisions borrow `message` and `author` slices: they are NOT copied
 *     and must remain valid for the lifetime of the repository (or until
 *     re-initialization). Passing NULL with a nonzero length is invalid.
 *   - Change names are copied into the repository name pool (NUL
 *     terminated) when staged; the staged record and committed revision
 *     borrow the pool copy. The caller's original string need not outlive
 *     strata_stage().
 *   - Branch/tag names are borrowed slices, like revision messages.
 *   - `*_resolve_at` scratch arrays are caller storage for the temporary
 *     SUVMP rule registry. Insufficient capacity fails with
 *     STRATA_ERR_CAPACITY and does not modify repository state.
 *   - Count-returning queries (strata_status, strata_get_history,
 *     strata_log/_ex, strata_diff) may be called with out == NULL and
 *     capacity == 0 to learn the total; they write nothing then.
 *   - Failed operations never publish revisions or change branch heads;
 *     a failed commit retains its staged changes and name-pool copies.
 *
 * Version rules:
 *   - The baseline is exactly SuperUnicode 0.1.0. No earlier history is
 *     invented; resolving a pre-0.1.0 version reports NOT_FOUND.
 *   - An ordinary commit/revert must not have a version older than its
 *     parent. A merge commit must not be older than either parent.
 *   - Mutations sharing a version are ordered by revision creation
 *     order; a later-created rule wins at the same version, so a merge
 *     resolution made at the merge version takes precedence over both
 *     parents' operations at that version.
 *
 * Revision IDs are deterministic content hashes (64-bit FNV-1a with a
 * domain separator, explicit presence markers, lengths and all changes).
 * They are NOT cryptographic and not collision-resistant; STRATA detects
 * a collision only against revisions already in the repository and
 * rejects a duplicate ID instead of publishing a second revision. The
 * ID is an opaque token: 0 is reserved for "no revision".
 *
 * Freestanding C99, zero dynamic allocation. See
 * docs/suas/SUAS-023-strata.md for the normative specification.
 */

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#include "superunicode/sucs_types.h"
#include "superunicode/sucs_mutability.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================
 * Revision identifiers
 * ======================================================================== */

/* Content-hash revision identifier. 64-bit FNV-1a over a domain
 * separator, parent ids, version, timestamp, message/author presence and
 * lengths, and every change. Deterministic across platforms. Opaque;
 * non-cryptographic (see header notes). */
typedef uint64_t strata_rev_id_t;
#define STRATA_REV_NONE ((strata_rev_id_t)0u)

/* Caller-supplied logical timestamp (freestanding code has no clock;
 * hosts may use a counter, build number or wall time). */
typedef uint64_t strata_time_t;

/* Default fixed traversal capacity used by the legacy no-scratch
 * ancestry/log helpers. Override with -DSTRATA_TRAVERSAL_LIMIT=N. Larger
 * repositories must use the *_ex variants with caller scratch. */
#ifndef STRATA_TRAVERSAL_LIMIT
#define STRATA_TRAVERSAL_LIMIT 128u
#endif

/* ========================================================================
 * Status / error codes (SUVMP-style: 0 on success, negative on failure)
 * ======================================================================== */

typedef enum {
    STRATA_OK                    =  0,
    STRATA_ERR_NULL              = -1, /* NULL repo/buffer argument        */
    STRATA_ERR_INVALID_ARG       = -2, /* Bad argument (empty name, etc.)  */
    STRATA_ERR_CAPACITY          = -3, /* Caller buffer too small          */
    STRATA_ERR_NOT_FOUND         = -4, /* Branch/tag/revision not found    */
    STRATA_ERR_INVALID_REV       = -5, /* Unknown revision identifier      */
    STRATA_ERR_CONFLICT          = -6, /* Validation/merge conflict        */
    STRATA_ERR_INVALID_CP        = -7, /* Trap/sentinel/out-of-range cp    */
    STRATA_ERR_NO_BASELINE       = -8, /* Repository has no baseline yet   */
    STRATA_ERR_DUPLICATE         = -9, /* Branch/tag/baseline already there */
    STRATA_ERR_NOT_ALLOCATED     = -10, /* Change needs an allocated cp     */
    STRATA_ERR_VERSION           = -11, /* Invalid/older version            */
    STRATA_ERR_AMBIGUOUS_BASE    = -12  /* Multiple incomparable merge bases */
} strata_err_t;

/* ========================================================================
 * Character changes
 * ======================================================================== */

/* One character-level change, as recorded inside a revision. This is the
 * STRATA representation of an SUVMP mutation: the effective version is
 * the containing revision's version, so it is not duplicated here.
 * `name` points into the repository name pool (NUL-terminated copy made
 * at stage time) or is NULL; `name_length` excludes the terminator. */
typedef struct {
    sucs_suvmp_action_t action;
    sucs_suvmp_reason_t reason;
    sucs_char_t         source_cp;
    sucs_char_t         target_cp;
    const char         *name;
    uint16_t            name_length;
} strata_change_t;

/* ========================================================================
 * Revisions, branches, tags
 * ======================================================================== */

/* An immutable repertoire revision. `parents` holds 0 (baseline),
 * 1 (normal commit/revert) or 2 (merge) entries. Changes live in the
 * repository change pool at [change_offset, +change_count). A merge
 * revision normally has NO changes: its state comes from both parents'
 * ancestry; only explicit conflict resolutions are stored there.
 * `message`/`author` are borrowed caller slices and must outlive the
 * repository (like SUVMP rule name strings). */
typedef struct {
    strata_rev_id_t id;
    strata_rev_id_t parents[2];
    uint8_t         parent_count;
    sucs_version_t  version;
    strata_time_t   timestamp;
    const char     *message;
    uint16_t        message_length;
    const char     *author;
    uint16_t        author_length;
    size_t          change_offset;
    size_t          change_count;
} strata_revision_t;

/* A named development line. `head` is STRATA_REV_NONE until the branch
 * has a revision (only possible for "main" before baseline). The name is
 * a borrowed slice that must outlive the repository. */
typedef struct {
    const char     *name;
    uint16_t        name_length;
    strata_rev_id_t head;
} strata_branch_t;

/* A named pointer to a revision, conventionally a release (0.1.0). The
 * name is a borrowed slice. */
typedef struct {
    const char     *name;
    uint16_t        name_length;
    strata_rev_id_t rev;
} strata_tag_t;

/* Sentinel for "detached HEAD" (checked out at a revision, not a branch). */
#define STRATA_NO_BRANCH ((size_t)-1)

/* The repository: caller-backed storage + checkout state.
 *
 * `current_rev` is the checkout position commits parent from;
 * `current_branch` is the selected branch index, or STRATA_NO_BRANCH
 * when detached. Staged changes are pending (see strata_status) until a
 * commit moves them into a revision. */
typedef struct {
    strata_revision_t *revisions;
    size_t             rev_count;
    size_t             rev_capacity;
    strata_change_t   *changes;
    size_t             change_count;
    size_t             change_capacity;
    char              *name_pool;
    size_t             name_pool_used;
    size_t             name_pool_capacity;
    strata_branch_t   *branches;
    size_t             branch_count;
    size_t             branch_capacity;
    strata_tag_t      *tags;
    size_t             tag_count;
    size_t             tag_capacity;
    strata_change_t   *staged;
    size_t             staged_count;
    size_t             staged_capacity;
    strata_rev_id_t    current_rev;
    size_t             current_branch;
    bool               has_baseline;
} strata_repo_t;

/* Caller-provided scratch for ancestry-dependent operations. `rules` backs
 * a temporary SUVMP registry (ancestry + staged rules); `walk` is split
 * into a DFS stack and visited-id set by the traversal helpers. Both
 * buffers must remain valid only for the duration of the call. The `_ex`
 * API variants take this struct; legacy variants supply fixed internal
 * scratch (STRATA_TRAVERSAL_LIMIT) and are therefore bounded. */
typedef struct {
    sucs_suvmp_rule_t *rules;
    size_t             rule_capacity;
    strata_rev_id_t   *walk;
    size_t             walk_capacity;
} strata_scratch_t;

/* ========================================================================
 * Diff and conflict records
 * ======================================================================== */

/* One codepoint whose effective state differs between two revisions.
 * Names are borrowed slices (NULL when the side is unallocated). */
typedef struct {
    sucs_char_t         cp;
    sucs_suvmp_state_t  from_state;
    sucs_suvmp_state_t  to_state;
    const char         *from_name;
    uint16_t            from_name_length;
    const char         *to_name;
    uint16_t            to_name_length;
} strata_diff_entry_t;

/* Kinds of branch-merge conflict. Classification is derived from the
 * final effective states of a codepoint on both heads plus the actions
 * that touched it; differences in state, name or redirect are conflicts. */
typedef enum {
    STRATA_CONFLICT_ALLOCATE = 0, /* Both sides allocate/modify the same cp */
    STRATA_CONFLICT_RENAME   = 1, /* Both sides rename the same cp          */
    STRATA_CONFLICT_DELETE_VS_MODIFY = 2, /* One deletes, other modifies   */
    STRATA_CONFLICT_RELOCATE = 3, /* Same source relocated differently     */
    STRATA_CONFLICT_MERGE    = 4, /* Same source merged differently        */
    STRATA_CONFLICT_TARGET   = 5  /* Different sources claim one target    */
} strata_conflict_kind_t;

/* One conflicting codepoint found by a branch merge. `left` is the
 * current branch, `right` is the branch being merged in. Names are
 * borrowed pool/UCD slices. */
typedef struct {
    strata_conflict_kind_t kind;
    sucs_char_t            cp;
    sucs_suvmp_action_t    left_action;
    sucs_suvmp_action_t    right_action;
    sucs_char_t            left_target;
    sucs_char_t            right_target;
    const char            *left_name;
    uint16_t               left_name_length;
    const char            *right_name;
    uint16_t               right_name_length;
} strata_conflict_t;

/* One entry of a codepoint's complete STRATA history. */
typedef struct {
    strata_rev_id_t     rev;
    sucs_version_t      version;
    sucs_suvmp_action_t action;
    sucs_suvmp_reason_t reason;
    sucs_char_t         source_cp;
    sucs_char_t         target_cp;
    const char         *name;
    uint16_t            name_length;
} strata_history_entry_t;

/* ========================================================================
 * Repository creation
 * ======================================================================== */

/* Initializes a repository over caller-owned storage. A buffer may be
 * NULL only when its capacity is 0; rev_capacity must be <= INT_MAX.
 * No state is created beyond an empty repository (call
 * strata_create_baseline next). */
int strata_repo_init(strata_repo_t      *repo,
                     strata_revision_t  *revisions, size_t rev_capacity,
                     strata_change_t    *changes,   size_t change_capacity,
                     char               *name_pool, size_t name_pool_capacity,
                     strata_change_t    *staged,    size_t staged_capacity,
                     strata_branch_t    *branches,  size_t branch_capacity,
                     strata_tag_t       *tags,      size_t tag_capacity);

/* Creates the initial 0.1.0 baseline revision (no changes, no parents)
 * and the initial "main" branch pointing at it, selected as current.
 * Returns STRATA_ERR_DUPLICATE if a baseline already exists. */
int strata_create_baseline(strata_repo_t  *repo,
                           strata_time_t   timestamp,
                           const char     *message, uint16_t message_length,
                           const char     *author,  uint16_t author_length,
                           strata_rev_id_t *out_rev);

/* ========================================================================
 * Staging, status, commit
 * ======================================================================== */

/* Stages one character change as pending. The change name (if any) is
 * copied into the repository name pool (with NUL terminator); the staged
 * record points at the pool copy, so caller strings may be reused after
 * this call. Shape is validated here (valid codepoints, required names,
 * source != target for relocate/merge); state validation against the
 * current revision happens at commit time. Pool exhaustion fails with
 * STRATA_ERR_CAPACITY without consuming staged capacity. */
int strata_stage(strata_repo_t *repo, const strata_change_t *change);

/* Reports pending (staged but uncommitted) changes: copies up to
 * `capacity` into `out` (NULL/0 is a count-only query) and returns the
 * total pending count, or STRATA_ERR_NULL for a NULL repository. */
int strata_status(const strata_repo_t *repo,
                  strata_change_t     *out, size_t capacity);

/* Commits all staged changes as a new immutable revision on top of the
 * current checkout position. `version` is the revision's SuperUnicode
 * version (staged rules take effect at this version) and must not be
 * older than the parent revision's version. `scratch` is caller storage
 * for the temporary SUVMP rule array used to validate changes against
 * the parent (ancestry + staged count rules); too small yields
 * STRATA_ERR_CAPACITY. On any failure no revision is created and staged
 * changes are retained. On success the staged area is cleared and the
 * current branch head advances. */
int strata_commit(strata_repo_t  *repo,
                  sucs_version_t  version,
                  strata_time_t   timestamp,
                  const char     *message, uint16_t message_length,
                  const char     *author,  uint16_t author_length,
                  sucs_suvmp_rule_t *scratch, size_t scratch_capacity,
                  strata_rev_id_t *out_rev);

/* Ancestry-dependent operations with explicit caller scratch. These are
 * unbounded by STRATA_TRAVERSAL_LIMIT; insufficient scratch returns
 * STRATA_ERR_CAPACITY without modifying repository state. */
int strata_commit_ex(strata_repo_t *repo, sucs_version_t version,
                     strata_time_t timestamp,
                     const char *message, uint16_t message_length,
                     const char *author, uint16_t author_length,
                     strata_scratch_t *scratch, strata_rev_id_t *out_rev);

/* ========================================================================
 * Revision access, checkout, log, ancestry
 * ======================================================================== */

/* Looks up a revision by id. `*out` receives a borrowed pointer into the
 * repository store (stable while the repository is not re-initialized). */
int strata_get_revision(const strata_repo_t *repo, strata_rev_id_t id,
                        const strata_revision_t **out);

size_t strata_revision_count(const strata_repo_t *repo);

/* Current checkout position (STRATA_REV_NONE before baseline). */
strata_rev_id_t strata_current_rev(const strata_repo_t *repo);

/* Checks out an existing revision (detached HEAD): subsequent commits
 * parent from it without moving any branch. NULL repo / unknown id fail. */
int strata_checkout(strata_repo_t *repo, strata_rev_id_t rev);

/* Lists ancestry of `from_rev` in log order (revision first, then parents
 * depth-first, first parent before second, each visited once). Copies
 * borrowed revision pointers into `out` up to `capacity` and returns the
 * number copied, or the total when out == NULL / capacity == 0. Uses a
 * fixed internal traversal stack (STRATA_TRAVERSAL_LIMIT); for larger
 * repositories use strata_log_ex. Unknown revision fails. */
int strata_log(const strata_repo_t *repo, strata_rev_id_t from_rev,
               const strata_revision_t **out, size_t capacity);

/* As strata_log, with caller-provided traversal scratch:
 * `scratch[0 .. capacity/2)` is the DFS stack,
 * `scratch[capacity/2 .. capacity)` the visited id set. Capacity must be
 * at least 2 * (number of revisions in the ancestry). Out == NULL is a
 * count-only query. */
int strata_log_ex(const strata_repo_t *repo, strata_rev_id_t from_rev,
                  const strata_revision_t **out, size_t capacity,
                  strata_rev_id_t *scratch, size_t scratch_capacity);

/* True iff both ids exist in the repository and `ancestor` is
 * `descendant` itself or reachable from it by following parents. Two
 * nonexistent ids are NEVER equal/ancestral. Uses a fixed traversal
 * limit (STRATA_TRAVERSAL_LIMIT); use _ex for larger repositories. */
bool strata_is_ancestor(const strata_repo_t *repo,
                        strata_rev_id_t ancestor, strata_rev_id_t descendant);

/* As strata_is_ancestor, with caller scratch (2 * revisions ids,
 * partitioned as in strata_log_ex). Returns false conservatively when the
 * scratch is insufficient; callers that must distinguish "unrelated" from
 * "could not traverse" use strata_is_ancestor_checked_ex. */
bool strata_is_ancestor_ex(const strata_repo_t *repo,
                           strata_rev_id_t ancestor, strata_rev_id_t descendant,
                           strata_rev_id_t *scratch, size_t scratch_capacity);

/* Checked ancestry query: returns 1 (true), 0 (false), or a negative
 * STRATA_ERR_* (including STRATA_ERR_CAPACITY for too-small scratch and
 * STRATA_ERR_INVALID_REV for an unknown descendant). */
int strata_is_ancestor_checked_ex(const strata_repo_t *repo,
                                  strata_rev_id_t ancestor,
                                  strata_rev_id_t descendant,
                                  strata_rev_id_t *scratch,
                                  size_t scratch_capacity);

/* ========================================================================
 * Branches and tags
 * ======================================================================== */

/* Creates a branch at `from_rev` (STRATA_REV_NONE means the current
 * revision). Does not switch to it. Name must be non-NULL and nonempty;
 * duplicates fail. */
int strata_branch_create(strata_repo_t *repo,
                         const char *name, uint16_t name_length,
                         strata_rev_id_t from_rev);

/* Selects a branch: current_rev becomes its head. Staged changes are
 * retained. Unknown branch fails. */
int strata_checkout_branch(strata_repo_t *repo,
                           const char *name, uint16_t name_length);

/* Head revision of a named branch. */
int strata_branch_head(const strata_repo_t *repo,
                       const char *name, uint16_t name_length,
                       strata_rev_id_t *out_head);

/* Creates a tag pointing at a revision (conventionally a release). */
int strata_tag_create(strata_repo_t *repo,
                      const char *name, uint16_t name_length,
                      strata_rev_id_t rev);

/* Resolves a tag name to its revision. */
int strata_tag_get(const strata_repo_t *repo,
                   const char *name, uint16_t name_length,
                   strata_rev_id_t *out_rev);

/* Deletes a tag; tagged revisions are never removed. */
int strata_tag_delete(strata_repo_t *repo,
                      const char *name, uint16_t name_length);

/* ========================================================================
 * Historical queries (always against the requested revision)
 * ======================================================================== */

/* Resolves a codepoint's SUVMP state/name as of `rev`: the UCD baseline
 * plus every change on rev's ancestry, evaluated at rev's version.
 * `scratch` holds the temporary SUVMP rule array (ancestry rule count);
 * too small yields STRATA_ERR_CAPACITY. The returned resolution's name is
 * a borrowed UCD/name-pool slice, valid while the repository lives.
 * STRATA_OK means the lookup itself succeeded: SUVMP's boolean return is
 * intentionally ignored because it is false for valid historical states
 * that do not hold a character (deleted / relocated away / merged from),
 * and the full resolution record is still authoritative in those cases.
 * Count-returning int APIs saturate to STRATA_ERR_CAPACITY above INT_MAX. */
int strata_resolve_at(const strata_repo_t *repo, strata_rev_id_t rev,
                      sucs_char_t cp,
                      sucs_suvmp_rule_t *scratch, size_t scratch_capacity,
                      sucs_suvmp_resolution_t *out_res);

int strata_resolve_at_ex(const strata_repo_t *repo, strata_rev_id_t rev,
                         sucs_char_t cp, strata_scratch_t *scratch,
                         sucs_suvmp_resolution_t *out_res);

bool strata_is_allocated_at(const strata_repo_t *repo, strata_rev_id_t rev,
                            sucs_char_t cp,
                            sucs_suvmp_rule_t *scratch,
                            size_t scratch_capacity);

/* Returns 1/0 or STRATA_ERR_* (including insufficient scratch). */
int strata_is_allocated_at_ex(const strata_repo_t *repo, strata_rev_id_t rev,
                              sucs_char_t cp, strata_scratch_t *scratch);

/* Effective name slice at `rev` (borrowed: UCD pool or name pool), or
 * NULL with length 0 when unallocated there. */
int strata_name_at(const strata_repo_t *repo, strata_rev_id_t rev,
                   sucs_char_t cp,
                   sucs_suvmp_rule_t *scratch, size_t scratch_capacity,
                   const char **out_name, uint16_t *out_length);

int strata_name_at_ex(const strata_repo_t *repo, strata_rev_id_t rev,
                      sucs_char_t cp, strata_scratch_t *scratch,
                      const char **out_name, uint16_t *out_length);

/* Resolves at the newest revision on the current checkout's ancestry
 * whose version is <= `version` (ties by creation order). Versions
 * before the baseline yield STRATA_ERR_NOT_FOUND — no history invented. */
int strata_resolve_at_version(const strata_repo_t *repo, sucs_version_t version,
                              sucs_char_t cp,
                              sucs_suvmp_rule_t *scratch,
                              size_t scratch_capacity,
                              sucs_suvmp_resolution_t *out_res);

int strata_resolve_at_version_ex(const strata_repo_t *repo,
                                 sucs_version_t version, sucs_char_t cp,
                                 strata_scratch_t *scratch,
                                 sucs_suvmp_resolution_t *out_res);

/* Complete revision-tagged history of a codepoint across the whole
 * repository, in creation order. Copies up to `capacity` entries (NULL
 * out is a count-only query) and returns the total. Invalid codepoints
 * return 0. */
size_t strata_get_history(const strata_repo_t *repo, sucs_char_t cp,
                          strata_history_entry_t *out, size_t capacity);

/* Compares effective repertoires at two revisions. Every codepoint
 * touched by either ancestry is resolved at both ends; differing
 * allocation/name/state yields one entry. Copies up to `capacity`
 * entries (NULL out is count-only) and returns the total, or a negative
 * error. Identical revisions yield 0. */
int strata_diff(const strata_repo_t *repo,
                strata_rev_id_t from_rev, strata_rev_id_t to_rev,
                sucs_suvmp_rule_t *scratch, size_t scratch_capacity,
                strata_diff_entry_t *out, size_t capacity);

int strata_diff_ex(const strata_repo_t *repo,
                   strata_rev_id_t from_rev, strata_rev_id_t to_rev,
                   strata_scratch_t *scratch,
                   strata_diff_entry_t *out, size_t capacity);

/* ========================================================================
 * Reset and revert
 * ======================================================================== */

/* Moves the current branch head (or detached position) to `rev` without
 * creating a revision; revisions are never altered or discarded. */
int strata_reset(strata_repo_t *repo, strata_rev_id_t rev);

/* Creates a new revision reversing every change in `target_rev` in
 * reverse order, reconstructing intermediate names from the target's own
 * operation sequence (a rename A->B then B->C reverts as C->B then
 * B->A). `target_rev` must be an ancestor of the current head and have at
 * least one change. `version` must not be older than the current head.
 * Reverting later than the target is rejected by state validation if
 * intervening changes make an inversion invalid. `name_scratch` holds
 * temporary previous-name copies (length-prefixed); it may be NULL only
 * when capacity is 0 and no names are needed. No name-pool capacity is
 * consumed on failure. Nothing is removed from history. */
int strata_revert(strata_repo_t *repo, strata_rev_id_t target_rev,
                  sucs_version_t version, strata_time_t timestamp,
                  const char *message, uint16_t message_length,
                  const char *author, uint16_t author_length,
                  sucs_suvmp_rule_t *scratch, size_t scratch_capacity,
                  char *name_scratch, size_t name_scratch_capacity,
                  strata_rev_id_t *out_rev);

int strata_revert_ex(strata_repo_t *repo, strata_rev_id_t target_rev,
                     sucs_version_t version, strata_time_t timestamp,
                     const char *message, uint16_t message_length,
                     const char *author, uint16_t author_length,
                     strata_scratch_t *scratch,
                     char *name_scratch, size_t name_scratch_capacity,
                     strata_rev_id_t *out_rev);

/* ========================================================================
 * Branch merging
 * ======================================================================== */

/* Merges branch `name` into the current position.
 *
 * The merge base is the newest (by creation order) common ancestor; if a
 * second common ancestor is not itself an ancestor of that base (criss-cross
 * topology) the merge is rejected with STRATA_ERR_AMBIGUOUS_BASE instead of
 * choosing an arbitrary base.
 * For every codepoint touched by either side, the FINAL effective state
 * on both heads is compared; a difference is a conflict (nothing is
 * committed). With no conflicts a merge revision with parents
 * [current head, other head] is created with NO changes: both parents'
 * ancestry already carries the history (no duplicate replay). If the
 * current head is an ancestor of the other head the operation is a
 * fast-forward (no merge revision).
 *
 * `version` must not be older than either parent. On conflict this
 * returns STRATA_ERR_CONFLICT, fills `conflicts` (NULL/0 is count-only)
 * and *out_conflict_total. Resolve by staging one semantically valid
 * resolution per conflicted codepoint, then call strata_commit_merge.
 */
int strata_merge(strata_repo_t *repo,
                 const char *name, uint16_t name_length,
                 sucs_version_t version, strata_time_t timestamp,
                 const char *message, uint16_t message_length,
                 const char *author, uint16_t author_length,
                 sucs_suvmp_rule_t *scratch, size_t scratch_capacity,
                 strata_conflict_t *conflicts, size_t conflict_capacity,
                 size_t *out_conflict_total,
                 strata_rev_id_t *out_rev);

int strata_merge_ex(strata_repo_t *repo,
                    const char *name, uint16_t name_length,
                    sucs_version_t version, strata_time_t timestamp,
                    const char *message, uint16_t message_length,
                    const char *author, uint16_t author_length,
                    strata_scratch_t *scratch,
                    strata_conflict_t *conflicts, size_t conflict_capacity,
                    size_t *out_conflict_total,
                    strata_rev_id_t *out_rev);

/* Completes a conflicted merge. The merge revision stores ONLY the
 * staged resolutions (never a replay of the other parent's changes).
 * Each conflicted codepoint must have a staged change whose source (or,
 * for ALLOCATE, target) is that codepoint; merely mentioning it is not
 * enough — every resolution is validated against the combined ancestry
 * of both parents at the merge version. On failure nothing is published
 * and staged changes are retained. */
int strata_commit_merge(strata_repo_t *repo,
                        const char *name, uint16_t name_length,
                        sucs_version_t version, strata_time_t timestamp,
                        const char *message, uint16_t message_length,
                        const char *author, uint16_t author_length,
                        sucs_suvmp_rule_t *scratch, size_t scratch_capacity,
                        strata_conflict_t *conflicts, size_t conflict_capacity,
                        size_t *out_conflict_total,
                        strata_rev_id_t *out_rev);

int strata_commit_merge_ex(strata_repo_t *repo,
                           const char *name, uint16_t name_length,
                           sucs_version_t version, strata_time_t timestamp,
                           const char *message, uint16_t message_length,
                           const char *author, uint16_t author_length,
                           strata_scratch_t *scratch,
                           strata_conflict_t *conflicts,
                           size_t conflict_capacity,
                           size_t *out_conflict_total,
                           strata_rev_id_t *out_rev);

#ifdef __cplusplus
}
#endif

#endif /* STRATA_STRATA_H */
