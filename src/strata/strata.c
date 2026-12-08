#include "strata/strata.h"

/* ========================================================================
 * STRATA implementation
 *
 * All storage is caller-backed (revisions, changes, name pool, staging,
 * branches, tags, scratch arrays). Nothing allocates; no libc is used.
 * Historical state is reconstructed by replaying a revision's ancestry
 * through SUVMP: a temporary registry is built over caller scratch and
 * sucs_suvmp_resolve() answers the state/name query. STRATA and SUVMP
 * therefore cannot disagree about a character's history.
 *
 * Merge semantics: a merge revision has two parents and normally NO own
 * changes. Both parents' ancestries are already included when resolving
 * at the merge revision, so right-parent changes are never duplicated
 * into the merge's change list. Only explicit conflict resolutions are
 * recorded there, and they are validated against the combined ancestry
 * of both parents with the merge version (later-created rules win at
 * equal versions).
 * ======================================================================== */

/* ------------------------------------------------------------------------
 * Freestanding helpers (no <string.h>)
 * ------------------------------------------------------------------------ */

static bool strata_slice_ok(const char *s, uint16_t len) {
    return (len == 0u) || (s != NULL);
}

static bool strata_bytes_equal(const char *a, size_t a_len,
                               const char *b, size_t b_len) {
    size_t i;
    if (a_len != b_len) return false;
    if (a_len == 0u) return true;
    if (a == NULL || b == NULL) return false;
    for (i = 0u; i < a_len; i++) {
        if (a[i] != b[i]) return false;
    }
    return true;
}

/* SuperUnicode 0.1.0 is the first release; 0.0.0 and packed values above
 * 0x00FFFFFF are never valid versions or fallbacks. */
static bool strata_version_valid(sucs_version_t v) {
    return SUCS_VERSION_IS_VALID(v);
}

/* Count-returning APIs expose int totals; saturate to a documented error
 * instead of wrapping a size_t count into a negative value. */
static int strata_count_to_int(size_t n) {
    return (n > (size_t)0x7FFFFFFFu) ? STRATA_ERR_CAPACITY : (int)n;
}

static bool strata_cp_valid(sucs_char_t cp) {
    return (cp <= SUCS_MAX_CODEPOINT) && sucs_is_valid(cp);
}

/* Appends a NUL-terminated copy of a name slice to the pool. Capacity
 * arithmetic is written as subtractions to avoid size_t overflow. */
static const char *strata_pool_name(strata_repo_t *repo,
                                    const char *src, uint16_t len) {
    size_t off = repo->name_pool_used;
    size_t i;
    if (src == NULL || len == 0u) return NULL;
    if (off > repo->name_pool_capacity) return NULL;
    if ((size_t)len + 1u > repo->name_pool_capacity - off) return NULL;
    for (i = 0u; i < (size_t)len; i++) {
        repo->name_pool[off + i] = src[i];
    }
    repo->name_pool[off + (size_t)len] = '\0';
    repo->name_pool_used = off + (size_t)len + 1u;
    return &repo->name_pool[off];
}

static int strata_find_rev(const strata_repo_t *repo, strata_rev_id_t id) {
    size_t i;
    if (id == STRATA_REV_NONE) return -1;
    for (i = 0u; i < repo->rev_count; i++) {
        if (repo->revisions[i].id == id) return (int)i;
    }
    return -1;
}

static int strata_find_branch(const strata_repo_t *repo,
                              const char *name, uint16_t name_length) {
    size_t i;
    if (name == NULL || name_length == 0u) return -1;
    for (i = 0u; i < repo->branch_count; i++) {
        if (strata_bytes_equal(repo->branches[i].name,
                               repo->branches[i].name_length,
                               name, name_length)) {
            return (int)i;
        }
    }
    return -1;
}

static int strata_find_tag(const strata_repo_t *repo,
                           const char *name, uint16_t name_length) {
    size_t i;
    if (name == NULL || name_length == 0u) return -1;
    for (i = 0u; i < repo->tag_count; i++) {
        if (strata_bytes_equal(repo->tags[i].name,
                               repo->tags[i].name_length,
                               name, name_length)) {
            return (int)i;
        }
    }
    return -1;
}

/* ------------------------------------------------------------------------
 * Deterministic content hashing (64-bit FNV-1a, NOT cryptographic)
 * ------------------------------------------------------------------------ */

#define STRATA_FNV_BASIS ((uint64_t)14695981039346656037ULL)
#define STRATA_FNV_PRIME ((uint64_t)1099511628211ULL)

static uint64_t strata_hash_bytes(uint64_t h, const char *s, uint16_t len) {
    uint16_t i;
    h ^= (uint64_t)len;
    h *= STRATA_FNV_PRIME;
    for (i = 0u; i < len; i++) {
        h ^= (uint64_t)(unsigned char)s[i];
        h *= STRATA_FNV_PRIME;
    }
    return h;
}

static uint64_t strata_hash_u64(uint64_t h, uint64_t v) {
    int i;
    for (i = 0; i < 8; i++) {
        h ^= (uint64_t)((v >> (8 * i)) & 0xFFu);
        h *= STRATA_FNV_PRIME;
    }
    return h;
}

static uint64_t strata_hash_change(uint64_t h, const strata_change_t *c) {
    h = strata_hash_u64(h, (uint64_t)(unsigned char)c->action);
    h = strata_hash_u64(h, (uint64_t)(unsigned char)c->reason);
    h = strata_hash_u64(h, (uint64_t)c->source_cp);
    h = strata_hash_u64(h, (uint64_t)c->target_cp);
    /* Explicit presence marker so (name=NULL,len=N) and (name="",len=0)
     * cannot collide with a named change. */
    h = strata_hash_u64(h, (c->name != NULL) ? 1u : 0u);
    if (c->name != NULL) {
        h = strata_hash_bytes(h, c->name, c->name_length);
    }
    return h;
}

static strata_rev_id_t strata_compute_id(
        const strata_rev_id_t *parents, uint8_t parent_count,
        sucs_version_t version, strata_time_t timestamp,
        const char *message, uint16_t message_length,
        const char *author, uint16_t author_length,
        const strata_change_t *changes, size_t change_count) {
    static const char domain[] = "STRATA-023-V1";
    uint64_t h = STRATA_FNV_BASIS;
    size_t i;
    uint8_t p;
    for (i = 0u; domain[i] != '\0'; i++) {
        h ^= (uint64_t)(unsigned char)domain[i];
        h *= STRATA_FNV_PRIME;
    }
    h = strata_hash_u64(h, (uint64_t)parent_count);
    for (p = 0u; p < parent_count; p++) {
        h = strata_hash_u64(h, (uint64_t)parents[p]);
    }
    h = strata_hash_u64(h, (uint64_t)version);
    h = strata_hash_u64(h, (uint64_t)timestamp);
    h = strata_hash_u64(h, (message != NULL) ? 1u : 0u);
    if (message != NULL) h = strata_hash_bytes(h, message, message_length);
    h = strata_hash_u64(h, (author != NULL) ? 1u : 0u);
    if (author != NULL) h = strata_hash_bytes(h, author, author_length);
    h = strata_hash_u64(h, (uint64_t)change_count);
    for (i = 0u; i < change_count; i++) {
        h = strata_hash_change(h, &changes[i]);
    }
    return (h != 0u) ? (strata_rev_id_t)h : (strata_rev_id_t)1u;
}

/* ------------------------------------------------------------------------
 * Ancestry: iterative traversal with caller scratch
 *
 * scratch is partitioned: [0, cap/2) = DFS stack, [cap/2, cap) = visited
 * id set. Only existing ids are traversed. Both halves must be nonempty.
 * ------------------------------------------------------------------------ */

static bool strata_id_in_set(const strata_rev_id_t *set, size_t count,
                             strata_rev_id_t id) {
    size_t i;
    for (i = 0u; i < count; i++) {
        if (set[i] == id) return true;
    }
    return false;
}

static int strata_walk(const strata_repo_t *repo, strata_rev_id_t from,
                       const strata_revision_t **out, size_t out_cap,
                       strata_rev_id_t *scratch, size_t scratch_cap,
                       size_t *total) {
    size_t stack_cap;
    size_t visited_cap;
    strata_rev_id_t *stack;
    strata_rev_id_t *visited;
    size_t ns = 0u, nv = 0u, copied = 0u;
    int idx;
    *total = 0u;
    if (scratch == NULL) return STRATA_ERR_CAPACITY;
    stack_cap = scratch_cap / 2u;
    visited_cap = scratch_cap - stack_cap;
    stack = scratch;
    visited = scratch + stack_cap;
    idx = strata_find_rev(repo, from);
    if (idx < 0) return STRATA_ERR_INVALID_REV;
    if (stack_cap == 0u || visited_cap == 0u) {
        return STRATA_ERR_CAPACITY;
    }
    stack[ns++] = from;
    while (ns > 0u) {
        strata_rev_id_t id = stack[--ns];
        const strata_revision_t *r;
        uint8_t p;
        if (strata_id_in_set(visited, nv, id)) continue;
        if (nv >= visited_cap) return STRATA_ERR_CAPACITY;
        visited[nv++] = id;
        (*total)++;
        idx = strata_find_rev(repo, id);
        if (idx < 0) return STRATA_ERR_INVALID_REV;
        r = &repo->revisions[idx];
        if (out != NULL && copied < out_cap) {
            out[copied++] = r;
        }
        /* Reverse push order: first parent is popped (visited) first. */
        for (p = r->parent_count; p > 0u; p--) {
            strata_rev_id_t pid = r->parents[p - 1u];
            if (pid == STRATA_REV_NONE || strata_find_rev(repo, pid) < 0) {
                continue;
            }
            if (strata_id_in_set(visited, nv, pid)) continue;
            if (ns >= stack_cap) return STRATA_ERR_CAPACITY;
            stack[ns++] = pid;
        }
    }
    return STRATA_OK;
}

/* Checked reachability: returns true/false and reports traversal or
 * revision errors through *err. An insufficient scratch buffer is an
 * ERROR, never proof that two revisions are unrelated. */
static bool strata_reaches_ex_checked(const strata_repo_t *repo,
                                     strata_rev_id_t from,
                                     strata_rev_id_t seeking,
                                     strata_rev_id_t *scratch,
                                     size_t scratch_cap, int *err) {
    size_t total = 0u;
    size_t stack_cap;
    int e;
    *err = STRATA_OK;
    if (from == STRATA_REV_NONE || seeking == STRATA_REV_NONE) return false;
    e = strata_find_rev(repo, from);
    if (e < 0) { *err = STRATA_ERR_INVALID_REV; return false; }
    if (strata_find_rev(repo, seeking) < 0) return false;
    e = strata_walk(repo, from, NULL, 0u, scratch, scratch_cap, &total);
    if (e != STRATA_OK) { *err = e; return false; }
    stack_cap = scratch_cap / 2u;
    return strata_id_in_set(scratch + stack_cap, total, seeking);
}

static bool strata_reaches_checked(const strata_repo_t *repo,
                                   strata_rev_id_t from,
                                   strata_rev_id_t seeking, int *err) {
    strata_rev_id_t scratch[2u * STRATA_TRAVERSAL_LIMIT];
    return strata_reaches_ex_checked(repo, from, seeking, scratch,
                                     sizeof(scratch) / sizeof(scratch[0]),
                                     err);
}

static bool strata_reaches(const strata_repo_t *repo,
                           strata_rev_id_t from, strata_rev_id_t seeking) {
    int err = STRATA_OK;
    return strata_reaches_checked(repo, from, seeking, &err);
}

bool strata_is_ancestor(const strata_repo_t *repo,
                        strata_rev_id_t ancestor, strata_rev_id_t descendant) {
    if (repo == NULL) return false;
    return strata_reaches(repo, descendant, ancestor);
}

bool strata_is_ancestor_ex(const strata_repo_t *repo,
                           strata_rev_id_t ancestor, strata_rev_id_t descendant,
                           strata_rev_id_t *scratch, size_t scratch_capacity) {
    int err = STRATA_OK;
    if (repo == NULL || scratch == NULL) return false;
    return strata_reaches_ex_checked(repo, descendant, ancestor, scratch,
                                     scratch_capacity, &err);
}

int strata_is_ancestor_checked_ex(const strata_repo_t *repo,
                                  strata_rev_id_t ancestor,
                                  strata_rev_id_t descendant,
                                  strata_rev_id_t *scratch,
                                  size_t scratch_capacity) {
    int err = STRATA_OK;
    bool yes;
    if (repo == NULL || scratch == NULL) return STRATA_ERR_NULL;
    yes = strata_reaches_ex_checked(repo, descendant, ancestor, scratch,
                                    scratch_capacity, &err);
    if (err != STRATA_OK) return err;
    return yes ? 1 : 0;
}

/* ------------------------------------------------------------------------
 * Change validation and SUVMP conversion
 * ------------------------------------------------------------------------ */

static bool strata_action_known(sucs_suvmp_action_t a) {
    return a == SUCS_SUVMP_ACTION_ALLOCATE || a == SUCS_SUVMP_ACTION_RENAME ||
           a == SUCS_SUVMP_ACTION_RELOCATE || a == SUCS_SUVMP_ACTION_DELETE ||
           a == SUCS_SUVMP_ACTION_MERGE;
}

static bool strata_reason_known(sucs_suvmp_reason_t r) {
    return (int)r >= (int)SUCS_SUVMP_REASON_NONE &&
           (int)r <= (int)SUCS_SUVMP_REASON_REPLACEMENT;
}

static int strata_validate_shape(const strata_change_t *c) {
    if (c == NULL) return STRATA_ERR_NULL;
    if (!strata_action_known(c->action) || !strata_reason_known(c->reason)) {
        return STRATA_ERR_INVALID_ARG;
    }
    if (!strata_cp_valid(c->source_cp) || !strata_cp_valid(c->target_cp)) {
        return STRATA_ERR_INVALID_CP;
    }
    if (!strata_slice_ok(c->name, c->name_length)) {
        return STRATA_ERR_INVALID_ARG;
    }
    switch (c->action) {
    case SUCS_SUVMP_ACTION_ALLOCATE:
    case SUCS_SUVMP_ACTION_RENAME:
        if (c->source_cp != c->target_cp) return STRATA_ERR_INVALID_ARG;
        if (c->name == NULL || c->name_length == 0u) {
            return STRATA_ERR_INVALID_ARG;
        }
        break;
    case SUCS_SUVMP_ACTION_DELETE:
        if (c->source_cp != c->target_cp) return STRATA_ERR_INVALID_ARG;
        break;
    case SUCS_SUVMP_ACTION_RELOCATE:
    case SUCS_SUVMP_ACTION_MERGE:
        if (c->source_cp == c->target_cp) return STRATA_ERR_INVALID_ARG;
        break;
    default:
        return STRATA_ERR_INVALID_ARG;
    }
    return STRATA_OK;
}

static void strata_to_rule(const strata_change_t *c, sucs_version_t version,
                           sucs_suvmp_rule_t *rule) {
    rule->effective_version = version;
    rule->action = c->action;
    rule->reason = c->reason;
    rule->source_cp = c->source_cp;
    rule->target_cp = c->target_cp;
    rule->name = (c->action == SUCS_SUVMP_ACTION_DELETE) ? NULL : c->name;
}

static int strata_map_suvmp_err(int e) {
    if (e == (int)SUCS_SUVMP_ERR_FULL) return STRATA_ERR_CAPACITY;
    if (e == (int)SUCS_SUVMP_ERR_INVALID_CP ||
        e == (int)SUCS_SUVMP_ERR_TRAP_OR_SENTINEL) {
        return STRATA_ERR_INVALID_CP;
    }
    if (e == (int)SUCS_SUVMP_ERR_NULL) return STRATA_ERR_NULL;
    return STRATA_ERR_INVALID_ARG;
}

static bool strata_state_holds(sucs_suvmp_state_t s) {
    return s == SUCS_SUVMP_STATE_ACTIVE || s == SUCS_SUVMP_STATE_RENAMED ||
           s == SUCS_SUVMP_STATE_RELOCATED_TO;
}

/* A rule scope is: everything reachable from `left`, plus changes reachable
 * from `right` but not from `base`. Revisions are visited in GLOBAL creation
 * order, so equal-version rules follow creation order regardless of which
 * parent introduced them. Each revision is included at most once: shared
 * ancestors are never duplicated. */
typedef struct {
    strata_rev_id_t left;
    strata_rev_id_t right;
    strata_rev_id_t base;
} strata_rule_scope_t;

static bool strata_scope_includes(const strata_repo_t *repo,
                                   const strata_rule_scope_t *scope,
                                   strata_rev_id_t id,
                                   strata_scratch_t *s, int *err) {
    bool in_left = strata_reaches_ex_checked(repo, scope->left, id,
                                            s->walk, s->walk_capacity, err);
    bool in_right = false;
    if (*err != STRATA_OK) return false;
    if (scope->right != STRATA_REV_NONE) {
        in_right = strata_reaches_ex_checked(repo, scope->right, id,
                                            s->walk, s->walk_capacity, err);
        if (*err != STRATA_OK) return false;
        if (in_right && scope->base != STRATA_REV_NONE) {
            in_right = !strata_reaches_ex_checked(repo, scope->base, id,
                                                 s->walk, s->walk_capacity,
                                                 err);
            if (*err != STRATA_OK) return false;
        }
    }
    return in_left || in_right;
}

static int strata_scope_rule_count(const strata_repo_t *repo,
                                    const strata_rule_scope_t *scope,
                                    strata_scratch_t *s,
                                    size_t *out_count) {
    size_t ri, n = 0u;
    int err = STRATA_OK;
    *out_count = 0u;
    for (ri = 0u; ri < repo->rev_count; ri++) {
        if (strata_scope_includes(repo, scope, repo->revisions[ri].id,
                                  s, &err)) {
            n += repo->revisions[ri].change_count;
        }
        if (err != STRATA_OK) return err;
    }
    *out_count = n;
    return STRATA_OK;
}

static int strata_add_scope_rules(const strata_repo_t *repo,
                                   const strata_rule_scope_t *scope,
                                   strata_scratch_t *s,
                                   sucs_suvmp_registry_t *reg) {
    size_t ri, ci;
    int err = STRATA_OK;
    for (ri = 0u; ri < repo->rev_count; ri++) {
        const strata_revision_t *r = &repo->revisions[ri];
        if (!strata_scope_includes(repo, scope, r->id, s, &err)) {
            if (err != STRATA_OK) return err;
            continue;
        }
        for (ci = 0u; ci < r->change_count; ci++) {
            const strata_change_t *c = &repo->changes[r->change_offset + ci];
            sucs_suvmp_rule_t rule;
            int e;
            strata_to_rule(c, r->version, &rule);
            e = sucs_suvmp_add_rule(reg, &rule);
            if (e != (int)SUCS_SUVMP_OK) return strata_map_suvmp_err(e);
        }
    }
    return STRATA_OK;
}

static int strata_build_registry_ex(const strata_repo_t *repo,
                                     strata_rev_id_t rev,
                                     strata_scratch_t *scratch,
                                     sucs_suvmp_registry_t *out_reg) {
    strata_rule_scope_t scope;
    size_t n = 0u;
    int e;
    if (strata_find_rev(repo, rev) < 0) return STRATA_ERR_INVALID_REV;
    scope.left = rev;
    scope.right = STRATA_REV_NONE;
    scope.base = STRATA_REV_NONE;
    e = strata_scope_rule_count(repo, &scope, scratch, &n);
    if (e != STRATA_OK) return e;
    if (n > scratch->rule_capacity) return STRATA_ERR_CAPACITY;
    e = sucs_suvmp_registry_init(out_reg, scratch->rules,
                                 scratch->rule_capacity, true);
    if (e != (int)SUCS_SUVMP_OK) return strata_map_suvmp_err(e);
    return strata_add_scope_rules(repo, &scope, scratch, out_reg);
}

/* Registry for a merge of left+right since base: the union of both
 * histories, with shared ancestors represented once. */
static int strata_build_union_registry_ex(const strata_repo_t *repo,
                                            strata_rev_id_t left,
                                            strata_rev_id_t right,
                                            strata_rev_id_t base,
                                            strata_scratch_t *scratch,
                                            sucs_suvmp_registry_t *out_reg) {
    strata_rule_scope_t scope;
    size_t n = 0u;
    int e;
    scope.left = left;
    scope.right = right;
    scope.base = base;
    e = strata_scope_rule_count(repo, &scope, scratch, &n);
    if (e != STRATA_OK) return e;
    if (n > scratch->rule_capacity) return STRATA_ERR_CAPACITY;
    e = sucs_suvmp_registry_init(out_reg, scratch->rules,
                                 scratch->rule_capacity, true);
    if (e != (int)SUCS_SUVMP_OK) return strata_map_suvmp_err(e);
    return strata_add_scope_rules(repo, &scope, scratch, out_reg);
}

/* Validates one change against the registry at `version`, then records
 * it. Sequential validation means later staged changes see earlier ones. */
static int strata_validate_and_add(sucs_suvmp_registry_t *reg,
                                   const strata_change_t *c,
                                   sucs_version_t version) {
    sucs_suvmp_resolution_t res;
    sucs_suvmp_rule_t rule;
    int e;
    switch (c->action) {
    case SUCS_SUVMP_ACTION_ALLOCATE:
        if (sucs_suvmp_resolve(reg, version, c->target_cp, &res) &&
            strata_state_holds(res.state)) {
            return STRATA_ERR_CONFLICT;
        }
        break;
    case SUCS_SUVMP_ACTION_RENAME:
    case SUCS_SUVMP_ACTION_DELETE:
        if (!sucs_suvmp_resolve(reg, version, c->source_cp, &res) ||
            !strata_state_holds(res.state)) {
            return STRATA_ERR_NOT_ALLOCATED;
        }
        break;
    case SUCS_SUVMP_ACTION_RELOCATE:
        if (!sucs_suvmp_resolve(reg, version, c->source_cp, &res) ||
            !strata_state_holds(res.state)) {
            return STRATA_ERR_NOT_ALLOCATED;
        }
        if (sucs_suvmp_resolve(reg, version, c->target_cp, &res) &&
            strata_state_holds(res.state)) {
            return STRATA_ERR_CONFLICT;
        }
        break;
    case SUCS_SUVMP_ACTION_MERGE:
        if (!sucs_suvmp_resolve(reg, version, c->source_cp, &res) ||
            !strata_state_holds(res.state)) {
            return STRATA_ERR_NOT_ALLOCATED;
        }
        if (!sucs_suvmp_resolve(reg, version, c->target_cp, &res) ||
            !strata_state_holds(res.state)) {
            return STRATA_ERR_NOT_ALLOCATED;
        }
        break;
    default:
        return STRATA_ERR_INVALID_ARG;
    }
    strata_to_rule(c, version, &rule);
    e = sucs_suvmp_add_rule(reg, &rule);
    if (e != (int)SUCS_SUVMP_OK) return strata_map_suvmp_err(e);
    return STRATA_OK;
}

/* ------------------------------------------------------------------------
 * Revision creation
 * ------------------------------------------------------------------------ */

static sucs_version_t strata_parent_max_version(const strata_repo_t *repo,
                                                const strata_rev_id_t *parents,
                                                uint8_t parent_count) {
    sucs_version_t max_v = SUCS_VERSION_0_1_0;
    uint8_t p;
    for (p = 0u; p < parent_count; p++) {
        int idx = strata_find_rev(repo, parents[p]);
        if (idx >= 0 && repo->revisions[idx].version > max_v) {
            max_v = repo->revisions[idx].version;
        }
    }
    return max_v;
}

static int strata_append_revision(strata_repo_t *repo,
                                  const strata_rev_id_t *parents,
                                  uint8_t parent_count,
                                  sucs_version_t version,
                                  strata_time_t timestamp,
                                  const char *message, uint16_t message_length,
                                  const char *author, uint16_t author_length,
                                  const strata_change_t *changes,
                                  size_t change_count,
                                  strata_rev_id_t *out_rev) {
    strata_revision_t *r;
    strata_rev_id_t id;
    size_t i;
    uint8_t p;
    if (!strata_version_valid(version)) return STRATA_ERR_VERSION;
    if (parent_count > 2u) return STRATA_ERR_INVALID_ARG;
    if (parents == NULL && parent_count > 0u) return STRATA_ERR_NULL;
    if (!strata_slice_ok(message, message_length) ||
        !strata_slice_ok(author, author_length)) {
        return STRATA_ERR_INVALID_ARG;
    }
    for (p = 0u; p < parent_count; p++) {
        if (strata_find_rev(repo, parents[p]) < 0) {
            return STRATA_ERR_INVALID_REV;
        }
    }
    if (version < strata_parent_max_version(repo, parents, parent_count)) {
        return STRATA_ERR_VERSION;
    }
    if (repo->rev_count >= repo->rev_capacity) return STRATA_ERR_CAPACITY;
    if (change_count > repo->change_capacity - repo->change_count) {
        return STRATA_ERR_CAPACITY;
    }
    id = strata_compute_id(parents, parent_count, version, timestamp,
                           message, message_length, author, author_length,
                           changes, change_count);
    if (strata_find_rev(repo, id) >= 0) return STRATA_ERR_DUPLICATE;
    for (i = 0u; i < change_count; i++) {
        repo->changes[repo->change_count + i] = changes[i];
    }
    r = &repo->revisions[repo->rev_count];
    r->id = id;
    r->parent_count = parent_count;
    r->parents[0] = (parent_count > 0u) ? parents[0] : STRATA_REV_NONE;
    r->parents[1] = (parent_count > 1u) ? parents[1] : STRATA_REV_NONE;
    r->version = version;
    r->timestamp = timestamp;
    r->message = message;
    r->message_length = message_length;
    r->author = author;
    r->author_length = author_length;
    r->change_offset = repo->change_count;
    r->change_count = change_count;
    repo->change_count += change_count;
    repo->rev_count++;
    if (out_rev != NULL) *out_rev = id;
    return STRATA_OK;
}

/* ------------------------------------------------------------------------
 * Repository creation
 * ------------------------------------------------------------------------ */

int strata_repo_init(strata_repo_t      *repo,
                     strata_revision_t  *revisions, size_t rev_capacity,
                     strata_change_t    *changes,   size_t change_capacity,
                     char               *name_pool, size_t name_pool_capacity,
                     strata_change_t    *staged,    size_t staged_capacity,
                     strata_branch_t    *branches,  size_t branch_capacity,
                     strata_tag_t       *tags,      size_t tag_capacity) {
    if (repo == NULL) return STRATA_ERR_NULL;
    if (rev_capacity > (size_t)0x7FFFFFFF) return STRATA_ERR_CAPACITY;
    if ((rev_capacity > 0u && revisions == NULL) ||
        (change_capacity > 0u && changes == NULL) ||
        (name_pool_capacity > 0u && name_pool == NULL) ||
        (staged_capacity > 0u && staged == NULL) ||
        (branch_capacity > 0u && branches == NULL) ||
        (tag_capacity > 0u && tags == NULL)) {
        return STRATA_ERR_NULL;
    }
    repo->revisions = revisions;
    repo->rev_count = 0u;
    repo->rev_capacity = rev_capacity;
    repo->changes = changes;
    repo->change_count = 0u;
    repo->change_capacity = change_capacity;
    repo->name_pool = name_pool;
    repo->name_pool_used = 0u;
    repo->name_pool_capacity = name_pool_capacity;
    repo->staged = staged;
    repo->staged_count = 0u;
    repo->staged_capacity = staged_capacity;
    repo->branches = branches;
    repo->branch_count = 0u;
    repo->branch_capacity = branch_capacity;
    repo->tags = tags;
    repo->tag_count = 0u;
    repo->tag_capacity = tag_capacity;
    repo->current_rev = STRATA_REV_NONE;
    repo->current_branch = STRATA_NO_BRANCH;
    repo->has_baseline = false;
    return STRATA_OK;
}

int strata_create_baseline(strata_repo_t  *repo,
                           strata_time_t   timestamp,
                           const char     *message, uint16_t message_length,
                           const char     *author,  uint16_t author_length,
                           strata_rev_id_t *out_rev) {
    strata_rev_id_t id = STRATA_REV_NONE;
    int e;
    if (repo == NULL) return STRATA_ERR_NULL;
    if (!strata_slice_ok(message, message_length) ||
        !strata_slice_ok(author, author_length)) {
        return STRATA_ERR_INVALID_ARG;
    }
    if (repo->has_baseline) return STRATA_ERR_DUPLICATE;
    if (repo->branch_capacity < 1u || repo->branch_count >= repo->branch_capacity) {
        return STRATA_ERR_CAPACITY;
    }
    e = strata_append_revision(repo, NULL, 0u, SUCS_VERSION_0_1_0, timestamp,
                               message, message_length, author, author_length,
                               NULL, 0u, &id);
    if (e != STRATA_OK) return e;
    repo->branches[0].name = "main";
    repo->branches[0].name_length = 4u;
    repo->branches[0].head = id;
    repo->branch_count = 1u;
    repo->current_branch = 0u;
    repo->current_rev = id;
    repo->has_baseline = true;
    if (out_rev != NULL) *out_rev = id;
    return STRATA_OK;
}

/* ------------------------------------------------------------------------
 * Staging, status, commit
 * ------------------------------------------------------------------------ */

int strata_stage(strata_repo_t *repo, const strata_change_t *change) {
    strata_change_t copy;
    int e;
    if (repo == NULL || change == NULL) return STRATA_ERR_NULL;
    e = strata_validate_shape(change);
    if (e != STRATA_OK) return e;
    if (repo->staged_count >= repo->staged_capacity) {
        return STRATA_ERR_CAPACITY;
    }
    copy = *change;
    copy.name = NULL;
    copy.name_length = 0u;
    if (change->name != NULL) {
        copy.name = strata_pool_name(repo, change->name, change->name_length);
        if (copy.name == NULL) return STRATA_ERR_CAPACITY;
        copy.name_length = change->name_length;
    }
    repo->staged[repo->staged_count] = copy;
    repo->staged_count++;
    return STRATA_OK;
}

int strata_status(const strata_repo_t *repo,
                  strata_change_t     *out, size_t capacity) {
    size_t i, n;
    if (repo == NULL) return STRATA_ERR_NULL;
    if (out != NULL) {
        n = (repo->staged_count < capacity) ? repo->staged_count : capacity;
        for (i = 0u; i < n; i++) out[i] = repo->staged[i];
    }
    return strata_count_to_int(repo->staged_count);
}

int strata_commit_ex(strata_repo_t  *repo,
                  sucs_version_t  version,
                  strata_time_t   timestamp,
                  const char     *message, uint16_t message_length,
                  const char     *author,  uint16_t author_length,
                  strata_scratch_t *scratch,
                  strata_rev_id_t *out_rev) {
    sucs_suvmp_registry_t reg;
    strata_rev_id_t parents[2];
    strata_rev_id_t new_id = STRATA_REV_NONE;
    size_t i;
    int e;
    if (repo == NULL || scratch == NULL) return STRATA_ERR_NULL;
    if (!repo->has_baseline || repo->current_rev == STRATA_REV_NONE) {
        return STRATA_ERR_NO_BASELINE;
    }
    if (!strata_version_valid(version)) return STRATA_ERR_VERSION;
    if (repo->staged_count == 0u) return STRATA_ERR_INVALID_ARG;
    e = strata_build_registry_ex(repo, repo->current_rev, scratch, &reg);
    if (e != STRATA_OK) return e;
    for (i = 0u; i < repo->staged_count; i++) {
        e = strata_validate_and_add(&reg, &repo->staged[i], version);
        if (e != STRATA_OK) return e;
    }
    parents[0] = repo->current_rev;
    parents[1] = STRATA_REV_NONE;
    e = strata_append_revision(repo, parents, 1u, version, timestamp,
                               message, message_length, author, author_length,
                               repo->staged, repo->staged_count, &new_id);
    if (e != STRATA_OK) return e;
    repo->staged_count = 0u;
    repo->current_rev = new_id;
    if (repo->current_branch != STRATA_NO_BRANCH) {
        repo->branches[repo->current_branch].head = new_id;
    }
    if (out_rev != NULL) *out_rev = new_id;
    return STRATA_OK;
}
/* Legacy variant: fixed internal traversal stack. */
int strata_commit(strata_repo_t  *repo,
                  sucs_version_t  version,
                  strata_time_t   timestamp,
                  const char     *message, uint16_t message_length,
                  const char     *author,  uint16_t author_length,
                  sucs_suvmp_rule_t *rules, size_t rule_capacity,
                  strata_rev_id_t *out_rev) {
    strata_rev_id_t walk[2u * STRATA_TRAVERSAL_LIMIT];
    strata_scratch_t s;
    if (rules == NULL) return STRATA_ERR_NULL;
    s.rules = rules;
    s.rule_capacity = rule_capacity;
    s.walk = walk;
    s.walk_capacity = sizeof(walk) / sizeof(walk[0]);
    return strata_commit_ex(repo, version, timestamp, message, message_length,
                            author, author_length, &s, out_rev);
}

/* ------------------------------------------------------------------------
 * Revision access, checkout, log
 * ------------------------------------------------------------------------ */

int strata_get_revision(const strata_repo_t *repo, strata_rev_id_t id,
                        const strata_revision_t **out) {
    int idx;
    if (repo == NULL || out == NULL) return STRATA_ERR_NULL;
    idx = strata_find_rev(repo, id);
    if (idx < 0) return STRATA_ERR_INVALID_REV;
    *out = &repo->revisions[idx];
    return STRATA_OK;
}

size_t strata_revision_count(const strata_repo_t *repo) {
    return (repo != NULL) ? repo->rev_count : 0u;
}

strata_rev_id_t strata_current_rev(const strata_repo_t *repo) {
    return (repo != NULL) ? repo->current_rev : STRATA_REV_NONE;
}

int strata_checkout(strata_repo_t *repo, strata_rev_id_t rev) {
    if (repo == NULL) return STRATA_ERR_NULL;
    if (strata_find_rev(repo, rev) < 0) return STRATA_ERR_INVALID_REV;
    repo->current_rev = rev;
    repo->current_branch = STRATA_NO_BRANCH;
    return STRATA_OK;
}

static int strata_log_impl(const strata_repo_t *repo, strata_rev_id_t from_rev,
                           const strata_revision_t **out, size_t capacity,
                           strata_rev_id_t *scratch, size_t scratch_capacity) {
    size_t total = 0u;
    size_t copied;
    int e;
    if (repo == NULL) return STRATA_ERR_NULL;
    if (scratch == NULL) return STRATA_ERR_CAPACITY;
    e = strata_walk(repo, from_rev, out, capacity, scratch, scratch_capacity,
                    &total);
    if (e != STRATA_OK) return e;
    if (out == NULL) return strata_count_to_int(total); /* count-only */
    copied = (total < capacity) ? total : capacity;
    return strata_count_to_int(copied);
}

int strata_log(const strata_repo_t *repo, strata_rev_id_t from_rev,
               const strata_revision_t **out, size_t capacity) {
    strata_rev_id_t scratch[2u * STRATA_TRAVERSAL_LIMIT];
    return strata_log_impl(repo, from_rev, out, capacity, scratch,
                           sizeof(scratch) / sizeof(scratch[0]));
}

int strata_log_ex(const strata_repo_t *repo, strata_rev_id_t from_rev,
                  const strata_revision_t **out, size_t capacity,
                  strata_rev_id_t *scratch, size_t scratch_capacity) {
    return strata_log_impl(repo, from_rev, out, capacity, scratch,
                           scratch_capacity);
}

/* ------------------------------------------------------------------------
 * Branches and tags
 * ------------------------------------------------------------------------ */

int strata_branch_create(strata_repo_t *repo,
                         const char *name, uint16_t name_length,
                         strata_rev_id_t from_rev) {
    strata_branch_t *b;
    if (repo == NULL) return STRATA_ERR_NULL;
    if (name == NULL || name_length == 0u) return STRATA_ERR_INVALID_ARG;
    if (strata_find_branch(repo, name, name_length) >= 0) {
        return STRATA_ERR_DUPLICATE;
    }
    if (repo->branch_count >= repo->branch_capacity) {
        return STRATA_ERR_CAPACITY;
    }
    if (from_rev == STRATA_REV_NONE) {
        from_rev = repo->current_rev;
    } else if (strata_find_rev(repo, from_rev) < 0) {
        return STRATA_ERR_INVALID_REV;
    }
    if (from_rev == STRATA_REV_NONE) return STRATA_ERR_NO_BASELINE;
    b = &repo->branches[repo->branch_count++];
    b->name = name;
    b->name_length = name_length;
    b->head = from_rev;
    return STRATA_OK;
}

int strata_checkout_branch(strata_repo_t *repo,
                           const char *name, uint16_t name_length) {
    int idx;
    if (repo == NULL) return STRATA_ERR_NULL;
    idx = strata_find_branch(repo, name, name_length);
    if (idx < 0) return STRATA_ERR_NOT_FOUND;
    repo->current_branch = (size_t)idx;
    repo->current_rev = repo->branches[idx].head;
    return STRATA_OK;
}

int strata_branch_head(const strata_repo_t *repo,
                       const char *name, uint16_t name_length,
                       strata_rev_id_t *out_head) {
    int idx;
    if (repo == NULL || out_head == NULL) return STRATA_ERR_NULL;
    idx = strata_find_branch(repo, name, name_length);
    if (idx < 0) return STRATA_ERR_NOT_FOUND;
    *out_head = repo->branches[idx].head;
    return STRATA_OK;
}

int strata_tag_create(strata_repo_t *repo,
                      const char *name, uint16_t name_length,
                      strata_rev_id_t rev) {
    strata_tag_t *t;
    if (repo == NULL) return STRATA_ERR_NULL;
    if (name == NULL || name_length == 0u) return STRATA_ERR_INVALID_ARG;
    if (strata_find_tag(repo, name, name_length) >= 0) {
        return STRATA_ERR_DUPLICATE;
    }
    if (repo->tag_count >= repo->tag_capacity) return STRATA_ERR_CAPACITY;
    if (strata_find_rev(repo, rev) < 0) return STRATA_ERR_INVALID_REV;
    t = &repo->tags[repo->tag_count++];
    t->name = name;
    t->name_length = name_length;
    t->rev = rev;
    return STRATA_OK;
}

int strata_tag_get(const strata_repo_t *repo,
                   const char *name, uint16_t name_length,
                   strata_rev_id_t *out_rev) {
    int idx;
    if (repo == NULL || out_rev == NULL) return STRATA_ERR_NULL;
    idx = strata_find_tag(repo, name, name_length);
    if (idx < 0) return STRATA_ERR_NOT_FOUND;
    *out_rev = repo->tags[idx].rev;
    return STRATA_OK;
}

int strata_tag_delete(strata_repo_t *repo,
                      const char *name, uint16_t name_length) {
    int idx;
    size_t i;
    if (repo == NULL) return STRATA_ERR_NULL;
    idx = strata_find_tag(repo, name, name_length);
    if (idx < 0) return STRATA_ERR_NOT_FOUND;
    for (i = (size_t)idx + 1u; i < repo->tag_count; i++) {
        repo->tags[i - 1u] = repo->tags[i];
    }
    repo->tag_count--;
    return STRATA_OK;
}

/* ------------------------------------------------------------------------
 * Historical queries
 * ------------------------------------------------------------------------ */

int strata_resolve_at_ex(const strata_repo_t *repo, strata_rev_id_t rev,
                         sucs_char_t cp, strata_scratch_t *scratch,
                         sucs_suvmp_resolution_t *out_res) {
    sucs_suvmp_registry_t reg;
    const strata_revision_t *r = NULL;
    int e;
    if (repo == NULL || scratch == NULL || out_res == NULL) {
        return STRATA_ERR_NULL;
    }
    if (!strata_cp_valid(cp)) return STRATA_ERR_INVALID_CP;
    e = strata_get_revision(repo, rev, &r);
    if (e != STRATA_OK) return e;
    e = strata_build_registry_ex(repo, rev, scratch, &reg);
    if (e != STRATA_OK) return e;
    (void)sucs_suvmp_resolve(&reg, r->version, cp, out_res);
    return STRATA_OK;
}

/* Legacy variant: fixed internal traversal stack. */
int strata_resolve_at(const strata_repo_t *repo, strata_rev_id_t rev,
                      sucs_char_t cp,
                      sucs_suvmp_rule_t *rules, size_t rule_capacity,
                      sucs_suvmp_resolution_t *out_res) {
    strata_rev_id_t walk[2u * STRATA_TRAVERSAL_LIMIT];
    strata_scratch_t s;
    if (rules == NULL || out_res == NULL) return STRATA_ERR_NULL;
    s.rules = rules;
    s.rule_capacity = rule_capacity;
    s.walk = walk;
    s.walk_capacity = sizeof(walk) / sizeof(walk[0]);
    return strata_resolve_at_ex(repo, rev, cp, &s, out_res);
}

int strata_is_allocated_at_ex(const strata_repo_t *repo, strata_rev_id_t rev,
                              sucs_char_t cp, strata_scratch_t *scratch) {
    sucs_suvmp_resolution_t res;
    int e = strata_resolve_at_ex(repo, rev, cp, scratch, &res);
    if (e != STRATA_OK) return e;
    return strata_state_holds(res.state) ? 1 : 0;
}

/* Legacy variant: fixed internal traversal stack. */
bool strata_is_allocated_at(const strata_repo_t *repo, strata_rev_id_t rev,
                            sucs_char_t cp,
                            sucs_suvmp_rule_t *rules,
                            size_t rule_capacity) {
    strata_rev_id_t walk[2u * STRATA_TRAVERSAL_LIMIT];
    strata_scratch_t s;
    if (rules == NULL) return false;
    s.rules = rules;
    s.rule_capacity = rule_capacity;
    s.walk = walk;
    s.walk_capacity = sizeof(walk) / sizeof(walk[0]);
    return strata_is_allocated_at_ex(repo, rev, cp, &s) == 1;
}

int strata_name_at_ex(const strata_repo_t *repo, strata_rev_id_t rev,
                      sucs_char_t cp, strata_scratch_t *scratch,
                      const char **out_name, uint16_t *out_length) {
    sucs_suvmp_resolution_t res;
    int e;
    if (out_name == NULL || out_length == NULL) return STRATA_ERR_NULL;
    e = strata_resolve_at_ex(repo, rev, cp, scratch, &res);
    if (e != STRATA_OK) return e;
    if (!strata_state_holds(res.state)) {
        *out_name = NULL;
        *out_length = 0u;
        return STRATA_OK;
    }
    *out_name = res.name;
    *out_length = res.name_length;
    return STRATA_OK;
}

/* Legacy variant: fixed internal traversal stack. */
int strata_name_at(const strata_repo_t *repo, strata_rev_id_t rev,
                   sucs_char_t cp,
                   sucs_suvmp_rule_t *rules, size_t rule_capacity,
                   const char **out_name, uint16_t *out_length) {
    strata_rev_id_t walk[2u * STRATA_TRAVERSAL_LIMIT];
    strata_scratch_t s;
    if (rules == NULL || out_name == NULL || out_length == NULL) {
        return STRATA_ERR_NULL;
    }
    s.rules = rules;
    s.rule_capacity = rule_capacity;
    s.walk = walk;
    s.walk_capacity = sizeof(walk) / sizeof(walk[0]);
    return strata_name_at_ex(repo, rev, cp, &s, out_name, out_length);
}

int strata_resolve_at_version_ex(const strata_repo_t *repo,
                                 sucs_version_t version, sucs_char_t cp,
                                 strata_scratch_t *scratch,
                                 sucs_suvmp_resolution_t *out_res) {
    strata_rev_id_t best = STRATA_REV_NONE;
    size_t i, best_idx = 0u;
    int walk_err = STRATA_OK;
    if (repo == NULL || scratch == NULL || out_res == NULL) {
        return STRATA_ERR_NULL;
    }
    if (!strata_cp_valid(cp)) return STRATA_ERR_INVALID_CP;
    if (repo->current_rev == STRATA_REV_NONE) return STRATA_ERR_NO_BASELINE;
    if (version < SUCS_VERSION_0_1_0) return STRATA_ERR_NOT_FOUND;
    for (i = 0u; i < repo->rev_count; i++) {
        const strata_revision_t *r = &repo->revisions[i];
        bool in_ancestry;
        if (r->version > version) continue;
        in_ancestry = strata_reaches_ex_checked(repo, repo->current_rev,
                                                r->id, scratch->walk,
                                                scratch->walk_capacity,
                                                &walk_err);
        if (walk_err != STRATA_OK) return walk_err;
        if (!in_ancestry) continue;
        if (best == STRATA_REV_NONE ||
            r->version > repo->revisions[best_idx].version ||
            (r->version == repo->revisions[best_idx].version && i > best_idx)) {
            best = r->id;
            best_idx = i;
        }
    }
    if (best == STRATA_REV_NONE) return STRATA_ERR_NOT_FOUND;
    return strata_resolve_at_ex(repo, best, cp, scratch, out_res);
}

/* Legacy variant: fixed internal traversal stack. */
int strata_resolve_at_version(const strata_repo_t *repo,
                              sucs_version_t version, sucs_char_t cp,
                              sucs_suvmp_rule_t *rules,
                              size_t rule_capacity,
                              sucs_suvmp_resolution_t *out_res) {
    strata_rev_id_t walk[2u * STRATA_TRAVERSAL_LIMIT];
    strata_scratch_t s;
    if (rules == NULL || out_res == NULL) return STRATA_ERR_NULL;
    s.rules = rules;
    s.rule_capacity = rule_capacity;
    s.walk = walk;
    s.walk_capacity = sizeof(walk) / sizeof(walk[0]);
    return strata_resolve_at_version_ex(repo, version, cp, &s, out_res);
}

size_t strata_get_history(const strata_repo_t *repo, sucs_char_t cp,
                          strata_history_entry_t *out, size_t capacity) {
    size_t total = 0u;
    size_t ri, ci;
    if (repo == NULL || !strata_cp_valid(cp)) return 0u;
    for (ri = 0u; ri < repo->rev_count; ri++) {
        const strata_revision_t *r = &repo->revisions[ri];
        for (ci = 0u; ci < r->change_count; ci++) {
            const strata_change_t *c = &repo->changes[r->change_offset + ci];
            if (c->source_cp != cp && c->target_cp != cp) continue;
            if (out != NULL && total < capacity) {
                strata_history_entry_t *e = &out[total];
                e->rev = r->id;
                e->version = r->version;
                e->action = c->action;
                e->reason = c->reason;
                e->source_cp = c->source_cp;
                e->target_cp = c->target_cp;
                e->name = c->name;
                e->name_length = c->name_length;
            }
            total++;
        }
    }
    return total;
}

/* ------------------------------------------------------------------------
 * Diff
 * ------------------------------------------------------------------------ */

static int strata_diff_candidate(const strata_repo_t *repo,
                                 strata_rev_id_t from_rev,
                                 strata_rev_id_t to_rev,
                                 size_t k, sucs_char_t *out_cp,
                                 strata_scratch_t *s, int *err) {
    size_t seen = 0u;
    size_t ri, ci;
    for (ri = 0u; ri < repo->rev_count; ri++) {
        const strata_revision_t *r = &repo->revisions[ri];
        bool in_from = strata_reaches_ex_checked(repo, from_rev, r->id,
                                                s->walk, s->walk_capacity, err);
        bool in_to;
        if (*err != STRATA_OK) return 0;
        in_to = strata_reaches_ex_checked(repo, to_rev, r->id,
                                         s->walk, s->walk_capacity, err);
        if (*err != STRATA_OK) return 0;
        if (!in_from && !in_to) continue;
        for (ci = 0u; ci < r->change_count; ci++) {
            const strata_change_t *c = &repo->changes[r->change_offset + ci];
            if (seen == k) { *out_cp = c->source_cp; return 1; }
            seen++;
            if (seen == k) { *out_cp = c->target_cp; return 1; }
            seen++;
        }
    }
    return 0;
}

static bool strata_names_equal(const sucs_suvmp_resolution_t *a,
                               const sucs_suvmp_resolution_t *b) {
    if (!strata_state_holds(a->state) || !strata_state_holds(b->state)) {
        return a->state == b->state;
    }
    return a->redirect_cp == b->redirect_cp &&
           strata_bytes_equal(a->name, a->name_length,
                              b->name, b->name_length);
}

int strata_diff_ex(const strata_repo_t *repo,
                   strata_rev_id_t from_rev, strata_rev_id_t to_rev,
                   strata_scratch_t *scratch,
                   strata_diff_entry_t *out, size_t capacity) {
    size_t total = 0u;
    size_t k;
    sucs_char_t cp;
    int walk_err = STRATA_OK;
    if (repo == NULL || scratch == NULL) return STRATA_ERR_NULL;
    if (strata_find_rev(repo, from_rev) < 0 ||
        strata_find_rev(repo, to_rev) < 0) {
        return STRATA_ERR_INVALID_REV;
    }
    for (k = 0u;
         strata_diff_candidate(repo, from_rev, to_rev, k, &cp, scratch,
                               &walk_err);
         k++) {
        size_t j;
        bool dup = false;
        sucs_suvmp_resolution_t ra, rb;
        int e;
        if (walk_err != STRATA_OK) return walk_err;
        for (j = 0u; j < k; j++) {
            sucs_char_t earlier;
            if (strata_diff_candidate(repo, from_rev, to_rev, j, &earlier,
                                      scratch, &walk_err) &&
                earlier == cp) {
                dup = true;
                break;
            }
            if (walk_err != STRATA_OK) return walk_err;
        }
        if (dup) continue;
        e = strata_resolve_at_ex(repo, from_rev, cp, scratch, &ra);
        if (e != STRATA_OK) return e;
        e = strata_resolve_at_ex(repo, to_rev, cp, scratch, &rb);
        if (e != STRATA_OK) return e;
        if (ra.state == rb.state && strata_names_equal(&ra, &rb)) continue;
        if (out != NULL && total < capacity) {
            strata_diff_entry_t *d = &out[total];
            d->cp = cp;
            d->from_state = ra.state;
            d->to_state = rb.state;
            d->from_name = strata_state_holds(ra.state) ? ra.name : NULL;
            d->from_name_length = strata_state_holds(ra.state)
                                      ? ra.name_length : 0u;
            d->to_name = strata_state_holds(rb.state) ? rb.name : NULL;
            d->to_name_length = strata_state_holds(rb.state)
                                    ? rb.name_length : 0u;
        }
        total++;
    }
    if (walk_err != STRATA_OK) return walk_err;
    return strata_count_to_int(total);
}

/* Legacy variant: fixed internal traversal stack. */
int strata_diff(const strata_repo_t *repo,
                strata_rev_id_t from_rev, strata_rev_id_t to_rev,
                sucs_suvmp_rule_t *rules, size_t rule_capacity,
                strata_diff_entry_t *out, size_t capacity) {
    strata_rev_id_t walk[2u * STRATA_TRAVERSAL_LIMIT];
    strata_scratch_t s;
    if (rules == NULL) return STRATA_ERR_NULL;
    s.rules = rules;
    s.rule_capacity = rule_capacity;
    s.walk = walk;
    s.walk_capacity = sizeof(walk) / sizeof(walk[0]);
    return strata_diff_ex(repo, from_rev, to_rev, &s, out, capacity);
}

/* ------------------------------------------------------------------------
 * Reset and revert
 * ------------------------------------------------------------------------ */

int strata_reset(strata_repo_t *repo, strata_rev_id_t rev) {
    if (repo == NULL) return STRATA_ERR_NULL;
    if (strata_find_rev(repo, rev) < 0) return STRATA_ERR_INVALID_REV;
    repo->current_rev = rev;
    if (repo->current_branch != STRATA_NO_BRANCH) {
        repo->branches[repo->current_branch].head = rev;
    }
    return STRATA_OK;
}

/* Length-prefixed name staging in caller scratch:
 * [u16 len LE][len bytes] -> payload pointer. `off` is advanced. */
static const char *strata_name_stage(char *buf, size_t cap, size_t *off,
                                     const char *src, uint16_t len,
                                     int *err) {
    size_t need = (size_t)2u + (size_t)len;
    size_t o = *off;
    uint16_t i;
    if (src == NULL || len == 0u) return NULL;
    if (o > cap || need > cap - o) {
        *err = STRATA_ERR_CAPACITY;
        return NULL;
    }
    buf[o] = (char)(uint8_t)(len & 0xFFu);
    buf[o + 1u] = (char)(uint8_t)((len >> 8) & 0xFFu);
    for (i = 0u; i < len; i++) {
        buf[o + 2u + i] = src[i];
    }
    *off = o + need;
    return &buf[o + 2u];
}

/* Name in effect immediately BEFORE original operation index `idx` of
 * `target`: the most recent earlier named op on that cp, else the name
 * resolved at the target's first parent. Result is staged in scratch. */
static const char *strata_prev_name(strata_repo_t *repo,
                                    const strata_revision_t *target,
                                    size_t idx, sucs_char_t cp,
                                    strata_scratch_t *scratch,
                                    char *nscratch, size_t nscratch_cap,
                                    size_t *noff, int *err) {
    size_t j;
    strata_rev_id_t parent_rev = (target->parent_count > 0u)
                                     ? target->parents[0]
                                     : STRATA_REV_NONE;
    for (j = 0u; j < idx; j++) {
        const strata_change_t *o =
            &repo->changes[target->change_offset + j];
        if (o->name == NULL || o->name_length == 0u) continue;
        if (((o->action == SUCS_SUVMP_ACTION_ALLOCATE ||
              o->action == SUCS_SUVMP_ACTION_RENAME) &&
             o->target_cp == cp) ||
            (o->action == SUCS_SUVMP_ACTION_MERGE && o->source_cp == cp)) {
            return strata_name_stage(nscratch, nscratch_cap, noff,
                                     o->name, o->name_length, err);
        }
    }
    {
        sucs_suvmp_resolution_t res;
        int e;
        /* No parent means no historical state: 0.0.0 is not a valid
         * SuperUnicode version and is never used as a fallback. */
        if (parent_rev == STRATA_REV_NONE) return NULL;
        e = strata_resolve_at_ex(repo, parent_rev, cp, scratch, &res);
        if (e != STRATA_OK) return NULL;
        if (!strata_state_holds(res.state) || res.name == NULL) return NULL;
        return strata_name_stage(nscratch, nscratch_cap, noff,
                                 res.name, res.name_length, err);
    }
}

int strata_revert_ex(strata_repo_t *repo, strata_rev_id_t target_rev,
                  sucs_version_t version, strata_time_t timestamp,
                  const char *message, uint16_t message_length,
                  const char *author, uint16_t author_length,
                  strata_scratch_t *scratch,
                  char *name_scratch, size_t name_scratch_capacity,
                  strata_rev_id_t *out_rev) {
    const strata_revision_t *target = NULL;
    sucs_suvmp_registry_t reg;
    strata_change_t *inv;
    strata_rev_id_t parents[2];
    strata_rev_id_t new_id = STRATA_REV_NONE;
    size_t n, i, out_n = 0u;
    size_t noff = 0u;
    size_t pool_need = 0u;
    int e, name_err;
    if (repo == NULL || scratch == NULL) return STRATA_ERR_NULL;
    if (!strata_slice_ok(message, message_length) ||
        !strata_slice_ok(author, author_length)) {
        return STRATA_ERR_INVALID_ARG;
    }
    if (!repo->has_baseline || repo->current_rev == STRATA_REV_NONE) {
        return STRATA_ERR_NO_BASELINE;
    }
    if (repo->staged_count > 0u) return STRATA_ERR_INVALID_ARG;
    if (!strata_version_valid(version)) return STRATA_ERR_VERSION;
    e = strata_get_revision(repo, target_rev, &target);
    if (e != STRATA_OK) return e;
    if (target->change_count == 0u) return STRATA_ERR_INVALID_ARG;
    if (!strata_is_ancestor(repo, target_rev, repo->current_rev)) {
        return STRATA_ERR_INVALID_REV;
    }
    if (target->change_count > repo->staged_capacity) {
        return STRATA_ERR_CAPACITY;
    }
    inv = repo->staged; /* verified empty; used as inversion staging */
    n = target->change_count;

    for (i = 0u; i < n; i++) {
        const strata_change_t *orig =
            &repo->changes[target->change_offset + (n - 1u - i)];
        size_t orig_idx = n - 1u - i;
        strata_change_t *c = &inv[out_n];
        const char *prev = NULL;
        name_err = STRATA_OK;
        c->action = SUCS_SUVMP_ACTION_DELETE;
        c->reason = SUCS_SUVMP_REASON_REPLACEMENT;
        c->source_cp = orig->source_cp;
        c->target_cp = orig->target_cp;
        c->name = NULL;
        c->name_length = 0u;
        switch (orig->action) {
        case SUCS_SUVMP_ACTION_ALLOCATE:
            c->action = SUCS_SUVMP_ACTION_DELETE;
            c->source_cp = orig->target_cp;
            c->target_cp = orig->target_cp;
            break;
        case SUCS_SUVMP_ACTION_DELETE:
            prev = strata_prev_name(repo, target, orig_idx, orig->source_cp,
                                    scratch,
                                    name_scratch, name_scratch_capacity,
                                    &noff, &name_err);
            if (prev == NULL) { e = (name_err != STRATA_OK) ? name_err : STRATA_ERR_CONFLICT; goto fail; }
            c->action = SUCS_SUVMP_ACTION_ALLOCATE;
            c->source_cp = orig->source_cp;
            c->target_cp = orig->source_cp;
            /* Temporarily store the scratch offset in name_length; patched
             * to the real length after the pool copy succeeds. */
            c->name = prev;
            c->name_length = 0u; /* real length patched from scratch header */
            break;
        case SUCS_SUVMP_ACTION_RENAME:
            prev = strata_prev_name(repo, target, orig_idx, orig->source_cp,
                                    scratch,
                                    name_scratch, name_scratch_capacity,
                                    &noff, &name_err);
            if (prev == NULL) { e = (name_err != STRATA_OK) ? name_err : STRATA_ERR_CONFLICT; goto fail; }
            c->action = SUCS_SUVMP_ACTION_RENAME;
            c->source_cp = orig->source_cp;
            c->target_cp = orig->source_cp;
            c->name = prev;
            c->name_length = 0u; /* patched below */
            break;
        case SUCS_SUVMP_ACTION_RELOCATE:
            prev = strata_prev_name(repo, target, orig_idx, orig->source_cp,
                                    scratch,
                                    name_scratch, name_scratch_capacity,
                                    &noff, &name_err);
            if (prev == NULL) {
                e = (name_err != STRATA_OK) ? name_err : STRATA_ERR_CONFLICT;
                goto fail;
            }
            c->action = SUCS_SUVMP_ACTION_RELOCATE;
            c->source_cp = orig->target_cp;
            c->target_cp = orig->source_cp;
            c->name = prev;
            c->name_length = 0u; /* patched from scratch header */
            break;
        case SUCS_SUVMP_ACTION_MERGE:
            prev = strata_prev_name(repo, target, orig_idx, orig->source_cp,
                                    scratch,
                                    name_scratch, name_scratch_capacity,
                                    &noff, &name_err);
            if (prev == NULL) { e = (name_err != STRATA_OK) ? name_err : STRATA_ERR_CONFLICT; goto fail; }
            c->action = SUCS_SUVMP_ACTION_ALLOCATE;
            c->source_cp = orig->source_cp;
            c->target_cp = orig->source_cp;
            c->name = prev;
            c->name_length = 0u; /* patched below */
            break;
        default:
            e = STRATA_ERR_INVALID_ARG; goto fail;
        }
        out_n++;
    }

    /* Validate inversions against the current state before copying any
     * names into the permanent pool. */
    e = strata_build_registry_ex(repo, repo->current_rev, scratch, &reg);
    if (e != STRATA_OK) goto fail;
    for (i = 0u; i < out_n; i++) {
        e = strata_validate_and_add(&reg, &inv[i], version);
        if (e != STRATA_OK) goto fail;
    }

    /* Pre-check pool capacity for all staged names; then copy. */
    for (i = 0u; i < out_n; i++) {
        size_t len;
        if (inv[i].name == NULL) continue;
        len = (size_t)(unsigned char)inv[i].name[-2] |
              ((size_t)(unsigned char)inv[i].name[-1] << 8);
        inv[i].name_length = (uint16_t)len; /* needed for stable id hashing */
        if (len > repo->name_pool_capacity - repo->name_pool_used - 1u) {
            e = STRATA_ERR_CAPACITY; goto fail;
        }
        pool_need += len + 1u;
    }
    if (pool_need > repo->name_pool_capacity - repo->name_pool_used) {
        e = STRATA_ERR_CAPACITY; goto fail;
    }
    /* Preflight every append failure source BEFORE copying names into the
     * permanent pool, so a failed revert cannot consume pool capacity. */
    parents[0] = repo->current_rev;
    parents[1] = STRATA_REV_NONE;
    {
        strata_rev_id_t pre_id = strata_compute_id(
            parents, 1u, version, timestamp, message, message_length,
            author, author_length, inv, out_n);
        if (strata_find_rev(repo, pre_id) >= 0) {
            e = STRATA_ERR_DUPLICATE; goto fail;
        }
        if (repo->rev_count >= repo->rev_capacity ||
            out_n > repo->change_capacity - repo->change_count) {
            e = STRATA_ERR_CAPACITY; goto fail;
        }
    }
    for (i = 0u; i < out_n; i++) {
        size_t len;
        const char *pool_copy;
        if (inv[i].name == NULL) continue;
        len = (size_t)(unsigned char)inv[i].name[-2] |
              ((size_t)(unsigned char)inv[i].name[-1] << 8);
        pool_copy = strata_pool_name(repo, inv[i].name, (uint16_t)len);
        if (pool_copy == NULL) { e = STRATA_ERR_CAPACITY; goto fail; }
        inv[i].name = pool_copy;
        inv[i].name_length = (uint16_t)len;
    }

    goto publish;
fail:
    repo->staged_count = 0u; /* internal inversions are not user staging */
    return e;
publish:
    parents[0] = repo->current_rev;
    parents[1] = STRATA_REV_NONE;
    e = strata_append_revision(repo, parents, 1u, version, timestamp,
                               message, message_length, author, author_length,
                               inv, out_n, &new_id);
    if (e != STRATA_OK) return e;
    repo->staged_count = 0u;
    repo->current_rev = new_id;
    if (repo->current_branch != STRATA_NO_BRANCH) {
        repo->branches[repo->current_branch].head = new_id;
    }
    if (out_rev != NULL) *out_rev = new_id;
    return STRATA_OK;
}
/* Legacy variant: fixed internal traversal stack. */
int strata_revert(strata_repo_t *repo, strata_rev_id_t target_rev,
                  sucs_version_t version, strata_time_t timestamp,
                  const char *message, uint16_t message_length,
                  const char *author, uint16_t author_length,
                  sucs_suvmp_rule_t *rules, size_t rule_capacity,
                  char *name_scratch, size_t name_scratch_capacity,
                  strata_rev_id_t *out_rev) {
    strata_rev_id_t walk[2u * STRATA_TRAVERSAL_LIMIT];
    strata_scratch_t s;
    if (rules == NULL) return STRATA_ERR_NULL;
    s.rules = rules;
    s.rule_capacity = rule_capacity;
    s.walk = walk;
    s.walk_capacity = sizeof(walk) / sizeof(walk[0]);
    return strata_revert_ex(repo, target_rev, version, timestamp, message,
                            message_length, author, author_length, &s,
                            name_scratch, name_scratch_capacity, out_rev);
}

/* ------------------------------------------------------------------------
 * Branch merging
 * ------------------------------------------------------------------------ */

static const strata_change_t *strata_side_change_at(
        const strata_repo_t *repo, strata_rev_id_t head,
        strata_rev_id_t base, size_t k,
        strata_scratch_t *s, int *err) {
    size_t ri, ci, seen = 0u;
    for (ri = 0u; ri < repo->rev_count; ri++) {
        const strata_revision_t *r = &repo->revisions[ri];
        bool in_head = strata_reaches_ex_checked(repo, head, r->id,
                                             s->walk, s->walk_capacity, err);
        if (*err != STRATA_OK) return NULL;
        if (!in_head) continue;
        bool in_base = base != STRATA_REV_NONE &&
                       strata_reaches_ex_checked(repo, base, r->id,
                                                s->walk,
                                                s->walk_capacity, err);
        if (*err != STRATA_OK) return NULL;
        if (in_base) {
            continue;
        }
        for (ci = 0u; ci < r->change_count; ci++) {
            if (seen == k) return &repo->changes[r->change_offset + ci];
            seen++;
        }
    }
    return NULL;
}

static sucs_suvmp_action_t strata_side_action(const strata_repo_t *repo,
                                              strata_rev_id_t head,
                                              strata_rev_id_t base,
                                              sucs_char_t cp,
                                              strata_scratch_t *s,
                                              int *err) {
    size_t k;
    const strata_change_t *c;
    for (k = 0u; (c = strata_side_change_at(repo, head, base, k, s, err)) != NULL; k++) {
        if (c->source_cp == cp || c->target_cp == cp) return c->action;
        if (*err != STRATA_OK) return SUCS_SUVMP_ACTION_ALLOCATE;
    }
    return SUCS_SUVMP_ACTION_ALLOCATE; /* fallback classification */
}

/* Number of unique changes on this side that touch cp. Only a codepoint
 * modified on BOTH sides can be a conflict; one-sided changes auto-merge. */
static size_t strata_side_touches(const strata_repo_t *repo,
                                  strata_rev_id_t head, strata_rev_id_t base,
                                  sucs_char_t cp, strata_scratch_t *s,
                                  int *err) {
    size_t k, n = 0u;
    const strata_change_t *c;
    for (k = 0u; (c = strata_side_change_at(repo, head, base, k, s, err)) != NULL; k++) {
        if (c->source_cp == cp || c->target_cp == cp) n++;
    }
    return n;
}

static int strata_candidate_cp(const strata_repo_t *repo,
                               strata_rev_id_t left, strata_rev_id_t right,
                               strata_rev_id_t base, size_t k,
                               sucs_char_t *out_cp,
                               strata_scratch_t *s, int *err) {
    size_t seen = 0u;
    size_t ri, ci;
    for (ri = 0u; ri < repo->rev_count; ri++) {
        const strata_revision_t *r = &repo->revisions[ri];
        bool left_side = strata_reaches_ex_checked(repo, left, r->id,
                                               s->walk, s->walk_capacity, err);
        if (*err != STRATA_OK) return 0;
        bool right_side = strata_reaches_ex_checked(repo, right, r->id,
                                                s->walk,
                                                s->walk_capacity, err);
        if (*err != STRATA_OK) return 0;
        if (right_side && base != STRATA_REV_NONE) {
            right_side = !strata_reaches_ex_checked(repo, base, r->id,
                                                   s->walk,
                                                   s->walk_capacity, err);
            if (*err != STRATA_OK) return 0;
        }
        if (!left_side && !right_side) continue;
        for (ci = 0u; ci < r->change_count; ci++) {
            const strata_change_t *c = &repo->changes[r->change_offset + ci];
            if (seen == k) { *out_cp = c->source_cp; return 1; }
            seen++;
            if (seen == k) { *out_cp = c->target_cp; return 1; }
            seen++;
        }
    }
    return 0;
}

/* Finds conflicts by comparing FINAL effective states on both heads for
 * every touched codepoint — not just raw operation overlap. */
static int strata_find_conflicts(const strata_repo_t *repo,
                                 strata_rev_id_t left_head,
                                 strata_rev_id_t right_head,
                                 strata_rev_id_t base,                                  strata_scratch_t *scratch,
                                 strata_conflict_t *out, size_t capacity,
                                 size_t *total) {
    size_t k;
    int walk_err = STRATA_OK;
    sucs_char_t cp;
    *total = 0u;
    walk_err = STRATA_OK;
    for (k = 0u;
         strata_candidate_cp(repo, left_head, right_head, base, k, &cp,
                                scratch, &walk_err); k++) {
        size_t j;
        bool dup = false;
        sucs_suvmp_resolution_t a, b;
        int e;
        for (j = 0u; j < k; j++) {
            sucs_char_t earlier;
            if (strata_candidate_cp(repo, left_head, right_head, base, j,
                                    &earlier, scratch, &walk_err) &&
                earlier == cp) {
                dup = true;
                break;
            }
        }
        if (dup) continue;
        if (strata_side_touches(repo, left_head, base, cp, scratch, &walk_err) == 0u ||
            strata_side_touches(repo, right_head, base, cp, scratch, &walk_err) == 0u) {
            continue; /* one-sided change: auto-merge, never a conflict */
        }
        e = strata_resolve_at_ex(repo, left_head, cp, scratch, &a);
        if (e != STRATA_OK) return e;
        e = strata_resolve_at_ex(repo, right_head, cp, scratch, &b);
        if (e != STRATA_OK) return e;
        if (a.state == b.state && strata_names_equal(&a, &b)) continue;
        if (out != NULL && *total < capacity) {
            strata_conflict_t *cf = &out[*total];
            sucs_suvmp_action_t la = strata_side_action(repo, left_head, base, cp, scratch, &walk_err);
            sucs_suvmp_action_t ra = strata_side_action(repo, right_head, base, cp, scratch, &walk_err);
            if (la == SUCS_SUVMP_ACTION_DELETE ||
                ra == SUCS_SUVMP_ACTION_DELETE) {
                cf->kind = STRATA_CONFLICT_DELETE_VS_MODIFY;
            } else if (la == SUCS_SUVMP_ACTION_RENAME &&
                       ra == SUCS_SUVMP_ACTION_RENAME) {
                cf->kind = STRATA_CONFLICT_RENAME;
            } else if (la == SUCS_SUVMP_ACTION_RELOCATE ||
                       ra == SUCS_SUVMP_ACTION_RELOCATE) {
                cf->kind = STRATA_CONFLICT_RELOCATE;
            } else if (la == SUCS_SUVMP_ACTION_MERGE ||
                       ra == SUCS_SUVMP_ACTION_MERGE) {
                cf->kind = STRATA_CONFLICT_MERGE;
            } else if (a.redirect_cp != b.redirect_cp &&
                       strata_state_holds(a.state) && strata_state_holds(b.state)) {
                cf->kind = STRATA_CONFLICT_TARGET;
            } else {
                cf->kind = STRATA_CONFLICT_ALLOCATE;
            }
            cf->cp = cp;
            cf->left_action = la;
            cf->right_action = ra;
            cf->left_target = a.redirect_cp;
            cf->right_target = b.redirect_cp;
            cf->left_name = strata_state_holds(a.state) ? a.name : NULL;
            cf->left_name_length = strata_state_holds(a.state)
                                       ? a.name_length : 0u;
            cf->right_name = strata_state_holds(b.state) ? b.name : NULL;
            cf->right_name_length = strata_state_holds(b.state)
                                        ? b.name_length : 0u;
        }
        (*total)++;
    }
    return walk_err;
}

/* True when a staged change is a valid resolution of conflict `cp`:
 * ALLOCATE must target it; every other action must source from it. */
static bool strata_resolution_for(const strata_change_t *c, sucs_char_t cp) {
    if (c->action == SUCS_SUVMP_ACTION_ALLOCATE) {
        return c->target_cp == cp;
    }
    return c->source_cp == cp;
}

/* Newest common ancestor by creation order. When another common ancestor
 * is not itself an ancestor of the chosen base, the topology is ambiguous
 * (criss-cross merges) and the merge is rejected rather than resolving an
 * arbitrary base. Traversal errors are propagated, never treated as
 * "unrelated". */
static strata_rev_id_t strata_merge_base_checked(const strata_repo_t *repo,
                                                 strata_rev_id_t a,
                                                 strata_rev_id_t b,
                                                 strata_scratch_t *s,
                                                 int *err,
                                                 bool *ambiguous) {
    int ia, ib, hi, i;
    strata_rev_id_t best = STRATA_REV_NONE;
    *err = STRATA_OK;
    *ambiguous = false;
    ia = strata_find_rev(repo, a);
    ib = strata_find_rev(repo, b);
    if (ia < 0 || ib < 0) {
        *err = STRATA_ERR_INVALID_REV;
        return STRATA_REV_NONE;
    }
    hi = (ia < ib) ? ia : ib;
    for (i = hi; i >= 0; i--) {
        strata_rev_id_t cand = repo->revisions[i].id;
        bool ra, rb;
        ra = strata_reaches_ex_checked(repo, a, cand, s->walk, s->walk_capacity, err);
        if (*err != STRATA_OK) return STRATA_REV_NONE;
        rb = strata_reaches_ex_checked(repo, b, cand, s->walk, s->walk_capacity, err);
        if (*err != STRATA_OK) return STRATA_REV_NONE;
        if (ra && rb) { best = cand; break; }
    }
    if (best == STRATA_REV_NONE) return STRATA_REV_NONE;
    for (i = hi; i >= 0; i--) {
        strata_rev_id_t cand = repo->revisions[i].id;
        bool ra, rb, covered;
        if (cand == best) continue;
        ra = strata_reaches_ex_checked(repo, a, cand, s->walk, s->walk_capacity, err);
        if (*err != STRATA_OK) return STRATA_REV_NONE;
        rb = strata_reaches_ex_checked(repo, b, cand, s->walk, s->walk_capacity, err);
        if (*err != STRATA_OK) return STRATA_REV_NONE;
        if (!ra || !rb) continue;
        covered = strata_reaches_ex_checked(repo, best, cand, s->walk,
                                          s->walk_capacity, err);
        if (*err != STRATA_OK) return STRATA_REV_NONE;
        if (!covered) {
            *ambiguous = true;
            return STRATA_REV_NONE;
        }
    }
    return best;
}

static int strata_do_merge(strata_repo_t *repo,
                           strata_rev_id_t other_head,
                           sucs_version_t version, strata_time_t timestamp,
                           const char *message, uint16_t message_length,
                           const char *author, uint16_t author_length,
                           strata_scratch_t *scratch,
                           strata_conflict_t *conflicts, size_t conflict_capacity,
                           size_t *out_conflict_total,
                           strata_rev_id_t *out_rev,
                           bool use_staged) {
    strata_rev_id_t base;
    bool ambiguous = false;
    strata_rev_id_t parents[2];
    strata_rev_id_t new_id = STRATA_REV_NONE;
    sucs_suvmp_registry_t reg;
    size_t total = 0u;
    size_t i;
    int e;
    {
        int cur_idx = strata_find_rev(repo, repo->current_rev);
        if (cur_idx < 0 ||
            version < repo->revisions[cur_idx].version) {
            return STRATA_ERR_VERSION;
        }
    }
    if (version < strata_parent_max_version(repo, &other_head, 1u)) {
        return STRATA_ERR_VERSION;
    }
    base = strata_merge_base_checked(repo, repo->current_rev, other_head,
                                      scratch, &e, &ambiguous);
    if (e != STRATA_OK) return e;
    if (ambiguous) return STRATA_ERR_AMBIGUOUS_BASE;
    e = strata_find_conflicts(repo, repo->current_rev, other_head, base,
                                  scratch, conflicts, conflict_capacity,
                                  &total);
    if (e != STRATA_OK) return e;
    if (out_conflict_total != NULL) *out_conflict_total = total;
    if (total > 0u && !use_staged) return STRATA_ERR_CONFLICT;
    if (use_staged && total > conflict_capacity) return STRATA_ERR_CAPACITY;

    if (use_staged) {
        /* Every conflict must have at least one semantically positioned
         * staged resolution; merely mentioning the codepoint is a no-op. */
        size_t ci;
        for (ci = 0u; ci < total; ci++) {
            bool covered = false;
            size_t si;
            for (si = 0u; si < repo->staged_count; si++) {
                if (strata_resolution_for(&repo->staged[si],
                                          conflicts[ci].cp)) {
                    covered = true;
                    break;
                }
            }
            if (!covered) return STRATA_ERR_CONFLICT;
        }
    }

    /* Validate staged resolutions against the combined ancestry of both
     * parents. Right-parent changes are represented once, not replayed
     * into the merge revision. */
    e = strata_build_union_registry_ex(repo, repo->current_rev, other_head,
                                           base, scratch, &reg);
    if (e != STRATA_OK) return e;
    if (use_staged) {
        for (i = 0u; i < repo->staged_count; i++) {
            e = strata_validate_and_add(&reg, &repo->staged[i], version);
            if (e != STRATA_OK) return e;
        }
    }

    /* Publish exactly once: staged resolutions only (possibly none). */
    parents[0] = repo->current_rev;
    parents[1] = other_head;
    e = strata_append_revision(repo, parents, 2u, version, timestamp,
                               message, message_length, author, author_length,
                               use_staged ? repo->staged : NULL,
                               use_staged ? repo->staged_count : 0u,
                               &new_id);
    if (e != STRATA_OK) return e;
    repo->staged_count = 0u;
    repo->current_rev = new_id;
    if (repo->current_branch != STRATA_NO_BRANCH) {
        repo->branches[repo->current_branch].head = new_id;
    }
    if (out_rev != NULL) *out_rev = new_id;
    return STRATA_OK;
}

static int strata_merge_common(strata_repo_t *repo,
                               const char *name, uint16_t name_length,
                               sucs_version_t version, strata_time_t timestamp,
                               const char *message, uint16_t message_length,
                               const char *author, uint16_t author_length,
                               strata_scratch_t *scratch,
                               strata_conflict_t *conflicts, size_t conflict_capacity,
                               size_t *out_conflict_total,
                               strata_rev_id_t *out_rev,
                               bool use_staged) {
    strata_rev_id_t other_head = STRATA_REV_NONE;
    int e;
    if (repo == NULL || name == NULL || scratch == NULL) {
        return STRATA_ERR_NULL;
    }
    if (!strata_slice_ok(message, message_length) ||
        !strata_slice_ok(author, author_length)) {
        return STRATA_ERR_INVALID_ARG;
    }
    if (!repo->has_baseline || repo->current_rev == STRATA_REV_NONE) {
        return STRATA_ERR_NO_BASELINE;
    }
    if (!strata_version_valid(version)) return STRATA_ERR_VERSION;
    e = strata_branch_head(repo, name, name_length, &other_head);
    if (e != STRATA_OK) return e;
    if (other_head == STRATA_REV_NONE) return STRATA_ERR_NOT_FOUND;
    if (other_head == repo->current_rev) {
        if (out_conflict_total != NULL) *out_conflict_total = 0u;
        if (out_rev != NULL) *out_rev = repo->current_rev;
        return STRATA_OK;
    }
    {
        int rel = strata_is_ancestor_checked_ex(repo, repo->current_rev,
                                             other_head, scratch->walk,
                                             scratch->walk_capacity);
        if (rel < 0) return rel;
        if (rel == 1) {
        /* Fast-forward: current head is behind the other head. Even a
         * no-merge integration must not move to a newer version than
         * the caller requested. */
        {
            int oidx = strata_find_rev(repo, other_head);
            if (oidx < 0 || version < repo->revisions[oidx].version) {
                return STRATA_ERR_VERSION;
            }
        }
        repo->current_rev = other_head;
        if (repo->current_branch != STRATA_NO_BRANCH) {
            repo->branches[repo->current_branch].head = other_head;
        }
        if (out_conflict_total != NULL) *out_conflict_total = 0u;
        if (out_rev != NULL) *out_rev = other_head;
        return STRATA_OK;
        }
    }
    if (!use_staged && repo->staged_count > 0u) {
        return STRATA_ERR_INVALID_ARG;
    }
    return strata_do_merge(repo, other_head, version, timestamp,
                           message, message_length, author, author_length,
                           scratch,
                           conflicts, conflict_capacity, out_conflict_total,
                           out_rev, use_staged);
}

int strata_merge_ex(strata_repo_t *repo,
                 const char *name, uint16_t name_length,
                 sucs_version_t version, strata_time_t timestamp,
                 const char *message, uint16_t message_length,
                 const char *author, uint16_t author_length,
                 strata_scratch_t *scratch,
                 strata_conflict_t *conflicts, size_t conflict_capacity,
                 size_t *out_conflict_total,
                 strata_rev_id_t *out_rev) {
    return strata_merge_common(repo, name, name_length, version, timestamp,
                               message, message_length, author,
                               author_length, scratch,
                               conflicts, conflict_capacity,
                               out_conflict_total, out_rev, false);
}
/* Legacy variant: fixed internal traversal stack. */
int strata_merge(strata_repo_t *repo,
                 const char *name, uint16_t name_length,
                 sucs_version_t version, strata_time_t timestamp,
                 const char *message, uint16_t message_length,
                 const char *author, uint16_t author_length,
                 sucs_suvmp_rule_t *rules, size_t rule_capacity,
                 strata_conflict_t *conflicts, size_t conflict_capacity,
                 size_t *out_conflict_total,
                 strata_rev_id_t *out_rev) {
    strata_rev_id_t walk[2u * STRATA_TRAVERSAL_LIMIT];
    strata_scratch_t s;
    if (rules == NULL) return STRATA_ERR_NULL;
    s.rules = rules;
    s.rule_capacity = rule_capacity;
    s.walk = walk;
    s.walk_capacity = sizeof(walk) / sizeof(walk[0]);
    return strata_merge_ex(repo, name, name_length, version, timestamp,
                       message, message_length, author, author_length,
                       &s, conflicts, conflict_capacity,
                       out_conflict_total, out_rev);
}

int strata_commit_merge_ex(strata_repo_t *repo,
                        const char *name, uint16_t name_length,
                        sucs_version_t version, strata_time_t timestamp,
                        const char *message, uint16_t message_length,
                        const char *author, uint16_t author_length,
                        strata_scratch_t *scratch,
                        strata_conflict_t *conflicts, size_t conflict_capacity,
                        size_t *out_conflict_total,
                        strata_rev_id_t *out_rev) {
    return strata_merge_common(repo, name, name_length, version, timestamp,
                               message, message_length, author,
                               author_length, scratch,
                               conflicts, conflict_capacity,
                               out_conflict_total, out_rev, true);
}
/* Legacy variant: fixed internal traversal stack. */
int strata_commit_merge(strata_repo_t *repo,
                        const char *name, uint16_t name_length,
                        sucs_version_t version, strata_time_t timestamp,
                        const char *message, uint16_t message_length,
                        const char *author, uint16_t author_length,
                        sucs_suvmp_rule_t *rules, size_t rule_capacity,
                        strata_conflict_t *conflicts, size_t conflict_capacity,
                        size_t *out_conflict_total,
                        strata_rev_id_t *out_rev) {
    strata_rev_id_t walk[2u * STRATA_TRAVERSAL_LIMIT];
    strata_scratch_t s;
    if (rules == NULL) return STRATA_ERR_NULL;
    s.rules = rules;
    s.rule_capacity = rule_capacity;
    s.walk = walk;
    s.walk_capacity = sizeof(walk) / sizeof(walk[0]);
    return strata_commit_merge_ex(repo, name, name_length, version, timestamp,
                       message, message_length, author, author_length,
                       &s, conflicts, conflict_capacity,
                       out_conflict_total, out_rev);
}
