#include <stdio.h>
#undef NDEBUG
#include <assert.h>
#include <string.h>
#include <stdbool.h>
#include "strata/strata.h"

/* Cross-system validation: STRATA owns revision history, SUVMP owns
 * character semantics. For every scenario the state reported through a
 * STRATA revision is compared against an INDEPENDENTLY built SUVMP registry
 * containing the same mutations at the same versions. */

static strata_revision_t s_revs[64];
static strata_change_t s_changes[128];
static char s_pool[8192];
static strata_change_t s_staged[16];
static strata_branch_t s_branches[8];
static strata_tag_t s_tags[8];
static sucs_suvmp_rule_t s_scratch[256];

#define SCRATCH_N 256u
#define V010 SUCS_VERSION_0_1_0
#define V020 ((sucs_version_t)0x00000200u) /* 0.2.0 */
#define V030 ((sucs_version_t)0x00000300u) /* 0.3.0 */

static void init_repo(strata_repo_t *r) {
    assert(strata_repo_init(r, s_revs, 64, s_changes, 128, s_pool, 8192,
                            s_staged, 16, s_branches, 8, s_tags, 8)
           == STRATA_OK);
}

static strata_rev_id_t baseline(strata_repo_t *r) {
    strata_rev_id_t id = STRATA_REV_NONE;
    assert(strata_create_baseline(r, 1000u, "baseline", 8u,
                                  "integration", 11u, &id) == STRATA_OK);
    return id;
}

static void stage(strata_repo_t *r, sucs_suvmp_action_t action,
                  sucs_char_t src, sucs_char_t dst, const char *name) {
    strata_change_t c;
    memset(&c, 0, sizeof(c));
    c.action = action;
    c.reason = (action == SUCS_SUVMP_ACTION_ALLOCATE)
                   ? SUCS_SUVMP_REASON_VERSIONED_ALLOC
                   : SUCS_SUVMP_REASON_CLARIFICATION;
    c.source_cp = src;
    c.target_cp = dst;
    c.name = name;
    c.name_length = name ? (uint16_t)strlen(name) : 0u;
    assert(strata_stage(r, &c) == STRATA_OK);
}

static strata_rev_id_t commit(strata_repo_t *r, sucs_version_t v,
                              uint64_t ts) {
    strata_rev_id_t id = STRATA_REV_NONE;
    assert(strata_commit(r, v, ts, "rev", 3u, "integration", 11u,
                         s_scratch, SCRATCH_N, &id) == STRATA_OK);
    return id;
}

static void cmp_state(strata_repo_t *r, strata_rev_id_t rev,
                      sucs_version_t v, sucs_char_t cp,
                      const sucs_suvmp_registry_t *reg, const char *label) {
    sucs_suvmp_resolution_t a, b;
    assert(strata_resolve_at(r, rev, cp, s_scratch, SCRATCH_N, &a) == STRATA_OK);
    /* resolve() returns false for deleted/relocated-away states but still
     * fills the record; state parity is what we compare here. */
    (void)sucs_suvmp_resolve(reg, v, cp, &b);
    if (a.state != b.state || a.origin_cp != b.origin_cp ||
        a.redirect_cp != b.redirect_cp || a.name_length != b.name_length ||
        (a.name_length && memcmp(a.name, b.name, a.name_length) != 0)) {
        printf("MISMATCH %s cp=%X rev=%llu v=%06X strata=%s/%.*s suvmp=%s/%.*s\n",
               label, (unsigned)cp, (unsigned long long)rev, (unsigned)v,
               sucs_suvmp_state_name(a.state), (int)a.name_length,
               a.name ? a.name : "", sucs_suvmp_state_name(b.state),
               (int)b.name_length, b.name ? b.name : "");
    }
    assert(a.state == b.state);
    assert(a.origin_cp == b.origin_cp);
    assert(a.redirect_cp == b.redirect_cp);
    assert(a.name_length == b.name_length);
    assert(a.name_length == 0u ||
           memcmp(a.name, b.name, a.name_length) == 0);
}

static void add_rule(sucs_suvmp_registry_t *reg, sucs_version_t v,
                     sucs_suvmp_action_t a, sucs_char_t src, sucs_char_t dst,
                     const char *name) {
    sucs_suvmp_rule_t r;
    memset(&r, 0, sizeof(r));
    r.effective_version = v;
    r.action = a;
    r.reason = (a == SUCS_SUVMP_ACTION_ALLOCATE)
                   ? SUCS_SUVMP_REASON_VERSIONED_ALLOC
                   : SUCS_SUVMP_REASON_CLARIFICATION;
    r.source_cp = src;
    r.target_cp = dst;
    r.name = name;
    assert(sucs_suvmp_add_rule(reg, &r) == SUCS_SUVMP_OK);
}

static void test_baseline_and_versions(void) {
    strata_repo_t r;
    strata_rev_id_t base;
    sucs_suvmp_rule_t rules[4];
    sucs_suvmp_registry_t suvmp;
    init_repo(&r);
    base = baseline(&r);
    assert(sucs_suvmp_registry_init(&suvmp, rules, 4u, true) ==
           SUCS_SUVMP_OK);
    cmp_state(&r, base, V010, 0x0041u, &suvmp, "baseline A");
    cmp_state(&r, base, V010, 0x2118u, &suvmp, "baseline 2118");
    {
        sucs_suvmp_resolution_t res;
        assert(strata_resolve_at_version(&r, V010, 0x0041u, s_scratch,
                                         SCRATCH_N, &res) == STRATA_OK);
        assert(strata_resolve_at_version(&r, SUCS_VERSION_PACK(0u, 0u, 9u),
                                         0x0041u, s_scratch, SCRATCH_N,
                                         &res) == STRATA_ERR_NOT_FOUND);
    }
    printf("[PASS] test_baseline_and_versions\n");
}

static void test_sequential_renames(void) {
    strata_repo_t r;
    strata_rev_id_t v1, v2, v3;
    sucs_suvmp_rule_t rules[8];
    sucs_suvmp_registry_t suvmp;
    init_repo(&r);
    (void)baseline(&r);
    stage(&r, SUCS_SUVMP_ACTION_ALLOCATE, 0x00131000u, 0x00131000u, "NAME A");
    v1 = commit(&r, V010, 1001u);
    stage(&r, SUCS_SUVMP_ACTION_RENAME, 0x00131000u, 0x00131000u, "NAME B");
    v2 = commit(&r, V020, 1002u);
    stage(&r, SUCS_SUVMP_ACTION_RENAME, 0x00131000u, 0x00131000u, "NAME C");
    v3 = commit(&r, V030, 1003u);

    assert(sucs_suvmp_registry_init(&suvmp, rules, 8u, true) == SUCS_SUVMP_OK);
    add_rule(&suvmp, V010, SUCS_SUVMP_ACTION_ALLOCATE, 0x00131000u,
             0x00131000u, "NAME A");
    cmp_state(&r, v1, V010, 0x00131000u, &suvmp, "rename stage 1");
    add_rule(&suvmp, V020, SUCS_SUVMP_ACTION_RENAME, 0x00131000u,
             0x00131000u, "NAME B");
    cmp_state(&r, v2, V020, 0x00131000u, &suvmp, "rename stage 2");
    add_rule(&suvmp, V030, SUCS_SUVMP_ACTION_RENAME, 0x00131000u,
             0x00131000u, "NAME C");
    cmp_state(&r, v3, V030, 0x00131000u, &suvmp, "rename stage 3");
    /* Historical revision keeps its own name after later commits. */
    {
        const char *nm = NULL;
        uint16_t len = 0u;
        assert(strata_name_at(&r, v1, 0x00131000u, s_scratch, SCRATCH_N,
                              &nm, &len) == STRATA_OK);
        assert(len == 6u && memcmp(nm, "NAME A", 6) == 0);
    }
    printf("[PASS] test_sequential_renames\n");
}

static void test_alloc_delete_relocate_merge(void) {
    strata_repo_t r;
    strata_rev_id_t v1, v2, v3, v4;
    sucs_suvmp_rule_t rules[8];
    sucs_suvmp_registry_t suvmp;
    init_repo(&r);
    (void)baseline(&r);
    stage(&r, SUCS_SUVMP_ACTION_ALLOCATE, 0x00131010u, 0x00131010u, "SOURCE");
    stage(&r, SUCS_SUVMP_ACTION_ALLOCATE, 0x00131011u, 0x00131011u, "TARGET");
    v1 = commit(&r, V010, 1001u);
    stage(&r, SUCS_SUVMP_ACTION_RELOCATE, 0x00131010u, 0x00131012u, NULL);
    v2 = commit(&r, V010, 1002u);
    stage(&r, SUCS_SUVMP_ACTION_MERGE, 0x00131012u, 0x00131011u, NULL);
    v3 = commit(&r, V010, 1003u);
    stage(&r, SUCS_SUVMP_ACTION_DELETE, 0x00131011u, 0x00131011u, NULL);
    v4 = commit(&r, V010, 1004u);

    assert(sucs_suvmp_registry_init(&suvmp, rules, 8u, true) == SUCS_SUVMP_OK);
    add_rule(&suvmp, V010, SUCS_SUVMP_ACTION_ALLOCATE, 0x00131010u,
             0x00131010u, "SOURCE");
    add_rule(&suvmp, V010, SUCS_SUVMP_ACTION_ALLOCATE, 0x00131011u,
             0x00131011u, "TARGET");
    cmp_state(&r, v1, V010, 0x00131010u, &suvmp, "alloc source");
    cmp_state(&r, v1, V010, 0x00131011u, &suvmp, "alloc target");
    add_rule(&suvmp, V010, SUCS_SUVMP_ACTION_RELOCATE, 0x00131010u,
             0x00131012u, NULL);
    cmp_state(&r, v2, V010, 0x00131010u, &suvmp, "relocated from");
    cmp_state(&r, v2, V010, 0x00131012u, &suvmp, "relocated to");
    add_rule(&suvmp, V010, SUCS_SUVMP_ACTION_MERGE, 0x00131012u,
             0x00131011u, NULL);
    cmp_state(&r, v3, V010, 0x00131012u, &suvmp, "merged from");
    add_rule(&suvmp, V010, SUCS_SUVMP_ACTION_DELETE, 0x00131011u,
             0x00131011u, NULL);
    cmp_state(&r, v4, V010, 0x00131011u, &suvmp, "deleted target");
    printf("[PASS] test_alloc_delete_relocate_merge\n");
}

static void test_branches_merge_and_resolution(void) {
    strata_repo_t r;
    strata_rev_id_t base, left, right, merged = STRATA_REV_NONE;
    sucs_suvmp_rule_t rules[8];
    sucs_suvmp_registry_t suvmp;
    strata_conflict_t confs[4];
    size_t nconf = 0u;
    init_repo(&r);
    base = baseline(&r);
    stage(&r, SUCS_SUVMP_ACTION_ALLOCATE, 0x00131020u, 0x00131020u, "SHARED");
    (void)commit(&r, V010, 1001u);
    assert(strata_branch_create(&r, "left", 4u, STRATA_REV_NONE) == STRATA_OK);
    assert(strata_checkout_branch(&r, "left", 4u) == STRATA_OK);
    stage(&r, SUCS_SUVMP_ACTION_RENAME, 0x00131020u, 0x00131020u, "LEFT NAME");
    left = commit(&r, V020, 1002u);
    assert(strata_checkout_branch(&r, "main", 4u) == STRATA_OK);
    stage(&r, SUCS_SUVMP_ACTION_RENAME, 0x00131020u, 0x00131020u, "RIGHT NAME");
    right = commit(&r, V020, 1003u);

    assert(strata_merge(&r, "left", 4u, V030, 1004u, "merge", 5u,
                        "integration", 11u, s_scratch, SCRATCH_N,
                        confs, 4u, &nconf, &merged) == STRATA_ERR_CONFLICT);
    assert(nconf == 1u && confs[0].cp == 0x00131020u);
    assert(strata_revision_count(&r) == 4u); /* nothing published */

    stage(&r, SUCS_SUVMP_ACTION_RENAME, 0x00131020u, 0x00131020u,
          "RESOLVED NAME");
    assert(strata_commit_merge(&r, "left", 4u, V030, 1005u, "resolved", 8u,
                               "integration", 11u, s_scratch, SCRATCH_N,
                               confs, 4u, &nconf, &merged) == STRATA_OK);
    assert(sucs_suvmp_registry_init(&suvmp, rules, 8u, true) == SUCS_SUVMP_OK);
    add_rule(&suvmp, V010, SUCS_SUVMP_ACTION_ALLOCATE, 0x00131020u,
             0x00131020u, "SHARED");
    add_rule(&suvmp, V030, SUCS_SUVMP_ACTION_RENAME, 0x00131020u,
             0x00131020u, "RESOLVED NAME");
    cmp_state(&r, merged, V030, 0x00131020u, &suvmp, "merge resolution");
    assert(strata_is_ancestor(&r, left, merged));
    assert(strata_is_ancestor(&r, right, merged));
    (void)base;
    printf("[PASS] test_branches_merge_and_resolution\n");
}

static void test_revert_and_failure_preservation(void) {
    strata_repo_t r;
    strata_rev_id_t v1, v2, back = STRATA_REV_NONE;
    sucs_suvmp_rule_t rules[8];
    sucs_suvmp_registry_t suvmp;
    char nbuf[256];
    size_t pool_before;
    init_repo(&r);
    (void)baseline(&r);
    stage(&r, SUCS_SUVMP_ACTION_ALLOCATE, 0x00131030u, 0x00131030u, "OLD NAME");
    v1 = commit(&r, V010, 1001u);
    stage(&r, SUCS_SUVMP_ACTION_RENAME, 0x00131030u, 0x00131030u, "NEW NAME");
    v2 = commit(&r, V020, 1002u);

    assert(strata_revert(&r, v2, V030, 1003u, "revert", 6u, "integration", 11u,
                         s_scratch, SCRATCH_N, nbuf, sizeof(nbuf),
                         &back) == STRATA_OK);
    assert(sucs_suvmp_registry_init(&suvmp, rules, 8u, true) == SUCS_SUVMP_OK);
    add_rule(&suvmp, V010, SUCS_SUVMP_ACTION_ALLOCATE, 0x00131030u,
             0x00131030u, "OLD NAME");
    add_rule(&suvmp, V030, SUCS_SUVMP_ACTION_RENAME, 0x00131030u,
             0x00131030u, "OLD NAME");
    cmp_state(&r, back, V030, 0x00131030u, &suvmp, "reverted name");

    /* Failed commit: staged changes survive, repository unchanged. */
    stage(&r, SUCS_SUVMP_ACTION_ALLOCATE, 0x00131031u, 0x00131031u, "PENDING");
    pool_before = r.name_pool_used;
    assert(strata_commit(&r, SUCS_VERSION_PACK(0u, 0u, 5u), 1004u,
                         "bad", 3u, "t", 1u, NULL, 0u, NULL) ==
           STRATA_ERR_NULL);
    {
        sucs_suvmp_rule_t tiny[1];
        assert(strata_commit(&r, V030, 1004u, "bad", 3u, "t", 1u, tiny, 1u,
                             NULL) == STRATA_ERR_CAPACITY);
    }
    assert(strata_status(&r, NULL, 0u) == 1);
    assert(r.name_pool_used == pool_before);
    assert(strata_revision_count(&r) == 4u);
    printf("[PASS] test_revert_and_failure_preservation\n");
}

static void test_capacity_and_traversal(void) {
    strata_repo_t r;
    strata_rev_id_t base, r1;
    strata_rev_id_t walk[8];
    int rel;
    init_repo(&r);
    base = baseline(&r);
    stage(&r, SUCS_SUVMP_ACTION_ALLOCATE, 0x00131040u, 0x00131040u, "CAP");
    r1 = commit(&r, V010, 1001u);

    /* Traversal exhaustion is an error, never "unrelated". */
    rel = strata_is_ancestor_checked_ex(&r, base, r1, NULL, 0u);
    assert(rel == STRATA_ERR_NULL);
    rel = strata_is_ancestor_checked_ex(&r, base, r1, walk, 1u);
    assert(rel == STRATA_ERR_CAPACITY);
    rel = strata_is_ancestor_checked_ex(&r, base, r1, walk, 8u);
    assert(rel == 1);
    rel = strata_is_ancestor_checked_ex(&r, r1, base, walk, 8u);
    assert(rel == 0);
    rel = strata_is_ancestor_checked_ex(&r, 0xDEADBEEFu, 0xDEADBEEFu,
                                       walk, 8u);
    /* Unknown ids are rejected, never reported as ancestral/equal. */
    assert(rel == STRATA_ERR_INVALID_REV);
    rel = strata_is_ancestor_checked_ex(&r, base, 0xDEADBEEFu, walk, 8u);
    assert(rel == STRATA_ERR_INVALID_REV);

    /* Registry reconstruction capacity is enforced exactly: one rule
     * in r1 ancestry, so zero scratch fails and one succeeds. */
    {
        sucs_suvmp_rule_t one[1];
        sucs_suvmp_resolution_t res;
        size_t before = strata_revision_count(&r);
        assert(strata_resolve_at(&r, r1, 0x00131040u, one, 0u,
                                 &res) == STRATA_ERR_CAPACITY);
        assert(strata_resolve_at(&r, r1, 0x00131040u, one, 1u,
                                 &res) == STRATA_OK);
        assert(strata_revision_count(&r) == before);
    }
    printf("[PASS] test_capacity_and_traversal\n");
}


static void test_ambiguous_merge_base(void) {
    strata_repo_t r;
    strata_rev_id_t base, a1, c1, m1 = STRATA_REV_NONE, m2 = STRATA_REV_NONE;
    strata_rev_id_t out = STRATA_REV_NONE;
    size_t nconf = 0u;
    init_repo(&r);
    base = baseline(&r);

    /* Two independent heads from the same base. */
    assert(strata_branch_create(&r, "a", 1u, base) == STRATA_OK);
    assert(strata_branch_create(&r, "c", 1u, base) == STRATA_OK);
    assert(strata_checkout_branch(&r, "a", 1u) == STRATA_OK);
    stage(&r, SUCS_SUVMP_ACTION_ALLOCATE, 0x00131050u, 0x00131050u, "A GLYPH");
    a1 = commit(&r, V010, 1001u);
    assert(strata_checkout_branch(&r, "c", 1u) == STRATA_OK);
    stage(&r, SUCS_SUVMP_ACTION_ALLOCATE, 0x00131051u, 0x00131051u, "C GLYPH");
    c1 = commit(&r, V010, 1002u);

    /* Cross merges built from the ORIGINAL heads (not from each other's
     * merge) produce two incomparable merge revisions. */
    assert(strata_branch_create(&r, "ma", 2u, a1) == STRATA_OK);
    assert(strata_branch_create(&r, "mc", 2u, c1) == STRATA_OK);
    assert(strata_checkout_branch(&r, "ma", 2u) == STRATA_OK);
    assert(strata_merge(&r, "c", 1u, V010, 1003u, "m1", 2u, "t", 1u,
                        s_scratch, SCRATCH_N, NULL, 0u, &nconf,
                        &m1) == STRATA_OK);
    assert(strata_checkout_branch(&r, "mc", 2u) == STRATA_OK);
    assert(strata_merge(&r, "a", 1u, V010, 1004u, "m2", 2u, "t", 1u,
                        s_scratch, SCRATCH_N, NULL, 0u, &nconf,
                        &m2) == STRATA_OK);
    assert(m1 != STRATA_REV_NONE && m2 != STRATA_REV_NONE);
    assert(!strata_is_ancestor(&r, m1, m2));
    assert(!strata_is_ancestor(&r, m2, m1));

    /* Neither merge is an ancestor of the other and both A1 and C1 are
     * common ancestors: the merge base is ambiguous and must be rejected. */
    assert(strata_checkout_branch(&r, "ma", 2u) == STRATA_OK);
    {
        size_t before = strata_revision_count(&r);
        assert(strata_merge(&r, "mc", 2u, V010, 1005u, "bad", 3u, "t", 1u,
                            s_scratch, SCRATCH_N, NULL, 0u, &nconf,
                            &out) == STRATA_ERR_AMBIGUOUS_BASE);
        assert(strata_revision_count(&r) == before);
        assert(out == STRATA_REV_NONE);
    }
    printf("[PASS] test_ambiguous_merge_base\n");
}


static void test_caller_scratch_ex_apis(void) {
    strata_repo_t r;
    strata_rev_id_t v1;
    strata_rev_id_t small_walk[2];
    strata_rev_id_t big_walk[64];
    sucs_suvmp_rule_t rules[64];
    strata_scratch_t small, big;
    sucs_suvmp_resolution_t res;
    strata_diff_entry_t diffs[4];
    int rc;
    init_repo(&r);
    (void)baseline(&r);
    stage(&r, SUCS_SUVMP_ACTION_ALLOCATE, 0x00131060u, 0x00131060u, "SCRATCH GLYPH");
    v1 = commit(&r, V010, 1001u);

    small.rules = rules;
    small.rule_capacity = 64u;
    small.walk = small_walk;
    small.walk_capacity = 2u; /* 1 stack + 1 visited: insufficient */
    big.rules = rules;
    big.rule_capacity = 64u;
    big.walk = big_walk;
    big.walk_capacity = 64u;

    assert(strata_resolve_at_ex(&r, v1, 0x00131060u, &small, &res) ==
           STRATA_ERR_CAPACITY);
    assert(strata_resolve_at_ex(&r, v1, 0x00131060u, &big, &res) == STRATA_OK);
    assert(strata_name_at_ex(&r, v1, 0x00131060u, &big, NULL, NULL) ==
           STRATA_ERR_NULL);
    rc = strata_is_allocated_at_ex(&r, v1, 0x00131060u, &big);
    assert(rc == 1);
    assert(strata_diff_ex(&r, STRATA_REV_NONE, v1, &small, diffs, 4u) < 0 ||
           strata_diff_ex(&r, STRATA_REV_NONE, v1, &big, diffs, 4u) == 1);

    /* Failed commit_ex with insufficient traversal scratch keeps staging. */
    stage(&r, SUCS_SUVMP_ACTION_ALLOCATE, 0x00131061u, 0x00131061u, "PENDING2");
    assert(strata_commit_ex(&r, V010, 1002u, "x", 1u, "t", 1u,
                            &small, NULL) == STRATA_ERR_CAPACITY);
    assert(strata_status(&r, NULL, 0u) == 1);
    assert(strata_revision_count(&r) == 2u);
    printf("[PASS] test_caller_scratch_ex_apis\n");
}

int main(void) {
    printf("--- Running STRATA x SUVMP Integration Tests ---\n");
    test_baseline_and_versions();
    test_sequential_renames();
    test_alloc_delete_relocate_merge();
    test_branches_merge_and_resolution();
    test_revert_and_failure_preservation();
    test_capacity_and_traversal();
    test_ambiguous_merge_base();
    test_caller_scratch_ex_apis();
    printf("--- ALL STRATA x SUVMP TESTS PASSED ---\n");
    return 0;
}
