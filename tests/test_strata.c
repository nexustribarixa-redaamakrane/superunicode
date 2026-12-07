#include <stdio.h>
#undef NDEBUG
#include <assert.h>
#include <string.h>
#include <stdbool.h>
#include "strata/strata.h"

/* STRATA (SUAS-023) tests: baseline, character operations, historical
 * queries, branches/merges/conflicts, diff, reset/revert, tags, errors. */

static strata_revision_t s_revs[64];
static strata_change_t s_changes[256];
static char s_pool[16384];
static strata_change_t s_staged[32];
static strata_branch_t s_branches[8];
static strata_tag_t s_tags[8];
static sucs_suvmp_rule_t s_scratch[512];

#define SCRATCH_N 512u

static void init_repo(strata_repo_t *repo) {
    assert(strata_repo_init(repo, s_revs, 64, s_changes, 256, s_pool, 16384,
                            s_staged, 32, s_branches, 8, s_tags, 8) == STRATA_OK);
}

static strata_rev_id_t make_baseline(strata_repo_t *repo) {
    strata_rev_id_t rev = STRATA_REV_NONE;
    assert(strata_create_baseline(repo, 1000u, "0.1.0 baseline", 14u,
                                  "strata-test", 11u, &rev) == STRATA_OK);
    assert(rev != STRATA_REV_NONE);
    return rev;
}

static void stage_ok(strata_repo_t *repo, sucs_suvmp_action_t action,
                     sucs_suvmp_reason_t reason,
                     sucs_char_t source_cp, sucs_char_t target_cp,
                     const char *name) {
    strata_change_t c;
    memset(&c, 0, sizeof(c));
    c.action = action;
    c.reason = reason;
    c.source_cp = source_cp;
    c.target_cp = target_cp;
    c.name = name;
    c.name_length = (name != NULL) ? (uint16_t)strlen(name) : 0u;
    assert(strata_stage(repo, &c) == STRATA_OK);
}

static strata_rev_id_t commit_ok(strata_repo_t *repo, uint64_t ts,
                                 const char *msg) {
    strata_rev_id_t rev = STRATA_REV_NONE;
    assert(strata_commit(repo, SUCS_VERSION_0_1_0, (strata_time_t)ts,
                         msg, (uint16_t)strlen(msg), "strata-test", 11u,
                         s_scratch, SCRATCH_N, &rev) == STRATA_OK);
    assert(rev != STRATA_REV_NONE);
    return rev;
}

static void assert_name_at(strata_repo_t *repo, strata_rev_id_t rev,
                           sucs_char_t cp, const char *expected) {
    const char *name = NULL;
    uint16_t len = 0u;
    assert(strata_name_at(repo, rev, cp, s_scratch, SCRATCH_N,
                          &name, &len) == STRATA_OK);
    assert(name != NULL);
    assert((size_t)len == strlen(expected));
    assert(memcmp(name, expected, len) == 0);
}

#define V010 SUCS_VERSION_0_1_0

static void test_baseline_and_queries(void) {
    strata_repo_t repo;
    strata_rev_id_t base;
    const strata_revision_t *r = NULL;
    init_repo(&repo);
    assert(strata_revision_count(&repo) == 0u);
    assert(strata_commit(&repo, V010, 1u, "x", 1u, "t", 1u,
                         s_scratch, SCRATCH_N, NULL) == STRATA_ERR_NO_BASELINE);
    base = make_baseline(&repo);
    assert(strata_create_baseline(&repo, 1001u, "again", 5u, "t", 1u, NULL)
           == STRATA_ERR_DUPLICATE);
    assert(strata_revision_count(&repo) == 1u);
    assert(strata_current_rev(&repo) == base);
    assert(strata_get_revision(&repo, base, &r) == STRATA_OK);
    assert(r->parent_count == 0u);
    assert(r->version == SUCS_VERSION_0_1_0);
    assert(r->change_count == 0u);
    /* Baseline repertoire = UCD bridge (SUVMP-effective baked names). */
    assert_name_at(&repo, base, 0x0041u, "LATIN CAPITAL LETTER A");
    assert_name_at(&repo, base, 0x2118u, "WEIERSTRASS ELLIPTIC FUNCTION");
    assert(strata_is_allocated_at(&repo, base, 0x0041u, s_scratch, SCRATCH_N));
    assert(!strata_is_allocated_at(&repo, base, 0x0149u, s_scratch, SCRATCH_N));
    assert(!strata_is_allocated_at(&repo, base, 0x00130000u, s_scratch, SCRATCH_N));
    /* Unknown revision is an error, never a silent fallback to latest. */
    assert(strata_name_at(&repo, 0xDEADBEEFu, 0x0041u, s_scratch, SCRATCH_N,
                          NULL, NULL) == STRATA_ERR_NULL);
    {
        const char *nm = NULL;
        uint16_t len = 0u;
        assert(strata_name_at(&repo, 0xDEADBEEFu, 0x0041u, s_scratch, SCRATCH_N,
                              &nm, &len) == STRATA_ERR_INVALID_REV);
    }
    /* No pre-0.1.0 history exists and none is invented. */
    {
        sucs_suvmp_resolution_t res;
        assert(strata_resolve_at_version(&repo, SUCS_VERSION_PACK(0u, 0u, 5u),
                                         0x0041u, s_scratch, SCRATCH_N,
                                         &res) == STRATA_ERR_NOT_FOUND);
    }
    printf("[PASS] test_baseline_and_queries\n");
}

static void test_allocate_rename_history(void) {
    strata_repo_t repo;
    strata_rev_id_t base, r1, r2;
    strata_history_entry_t hist[8];
    init_repo(&repo);
    base = make_baseline(&repo);

    stage_ok(&repo, SUCS_SUVMP_ACTION_ALLOCATE, SUCS_SUVMP_REASON_VERSIONED_ALLOC,
             0x00130000u, 0x00130000u, "TEST GLYPH ONE");
    assert(strata_status(&repo, NULL, 0u) == 1);
    r1 = commit_ok(&repo, 1001u, "allocate test glyph");
    assert(strata_status(&repo, NULL, 0u) == 0);
    assert_name_at(&repo, r1, 0x00130000u, "TEST GLYPH ONE");
    assert(!strata_is_allocated_at(&repo, base, 0x00130000u, s_scratch, SCRATCH_N));

    stage_ok(&repo, SUCS_SUVMP_ACTION_RENAME, SUCS_SUVMP_REASON_CLARIFICATION,
             0x00130000u, 0x00130000u, "TEST GLYPH RENAMED");
    r2 = commit_ok(&repo, 1002u, "rename test glyph");
    assert_name_at(&repo, r2, 0x00130000u, "TEST GLYPH RENAMED");
    /* Historical revision is immutable and still reports the old name. */
    assert_name_at(&repo, r1, 0x00130000u, "TEST GLYPH ONE");
    {
        sucs_suvmp_resolution_t res;
        assert(strata_resolve_at_version(&repo, V010, 0x00130000u,
                                         s_scratch, SCRATCH_N,
                                         &res) == STRATA_OK);
        assert(res.state == SUCS_SUVMP_STATE_RENAMED);
    }
    /* Complete character history in revision order. */
    assert(strata_get_history(&repo, 0x00130000u, hist, 8) == 2u);
    assert(hist[0].rev == r1 && hist[0].action == SUCS_SUVMP_ACTION_ALLOCATE);
    assert(hist[0].name_length == 14u &&
           memcmp(hist[0].name, "TEST GLYPH ONE", 14) == 0);
    assert(hist[1].rev == r2 && hist[1].action == SUCS_SUVMP_ACTION_RENAME);
    assert(hist[1].reason == SUCS_SUVMP_REASON_CLARIFICATION);
    printf("[PASS] test_allocate_rename_history\n");
}

static void test_relocate_merge_delete(void) {
    strata_repo_t repo;
    strata_rev_id_t r1, r2, r3, r4;
    sucs_suvmp_resolution_t res;
    init_repo(&repo);
    (void)make_baseline(&repo);

    stage_ok(&repo, SUCS_SUVMP_ACTION_ALLOCATE, SUCS_SUVMP_REASON_VERSIONED_ALLOC,
             0x00130010u, 0x00130010u, "MOVING GLYPH");
    stage_ok(&repo, SUCS_SUVMP_ACTION_ALLOCATE, SUCS_SUVMP_REASON_VERSIONED_ALLOC,
             0x00130011u, 0x00130011u, "REAL GLYPH");
    stage_ok(&repo, SUCS_SUVMP_ACTION_ALLOCATE, SUCS_SUVMP_REASON_VERSIONED_ALLOC,
             0x00130012u, 0x00130012u, "DUPLICATE GLYPH");
    r1 = commit_ok(&repo, 1001u, "allocate three glyphs");

    stage_ok(&repo, SUCS_SUVMP_ACTION_RELOCATE, SUCS_SUVMP_REASON_REORGANIZED,
             0x00130010u, 0x00130020u, NULL);
    r2 = commit_ok(&repo, 1002u, "relocate moving glyph");
    assert(!strata_is_allocated_at(&repo, r2, 0x00130010u, s_scratch, SCRATCH_N));
    assert_name_at(&repo, r2, 0x00130020u, "MOVING GLYPH");
    assert(strata_resolve_at(&repo, r2, 0x00130010u, s_scratch, SCRATCH_N,
                             &res) == STRATA_OK);
    assert(res.state == SUCS_SUVMP_STATE_RELOCATED_FROM);
    assert(res.redirect_cp == 0x00130020u);
    /* Source remains allocated at the historical revision r1. */
    assert_name_at(&repo, r1, 0x00130010u, "MOVING GLYPH");

    stage_ok(&repo, SUCS_SUVMP_ACTION_MERGE, SUCS_SUVMP_REASON_DUPLICATE,
             0x00130012u, 0x00130011u, NULL);
    r3 = commit_ok(&repo, 1003u, "merge duplicate glyph");
    assert(strata_resolve_at(&repo, r3, 0x00130012u, s_scratch, SCRATCH_N,
                             &res) == STRATA_OK);
    assert(res.state == SUCS_SUVMP_STATE_MERGED_FROM);
    assert(res.redirect_cp == 0x00130011u);
    assert_name_at(&repo, r3, 0x00130011u, "REAL GLYPH");

    stage_ok(&repo, SUCS_SUVMP_ACTION_DELETE, SUCS_SUVMP_REASON_DEPRECATED,
             0x00130020u, 0x00130020u, NULL);
    r4 = commit_ok(&repo, 1004u, "delete moved glyph");
    assert(strata_resolve_at(&repo, r4, 0x00130020u, s_scratch, SCRATCH_N,
                             &res) == STRATA_OK);
    assert(res.state == SUCS_SUVMP_STATE_DELETED);
    assert_name_at(&repo, r2, 0x00130020u, "MOVING GLYPH");
    printf("[PASS] test_relocate_merge_delete\n");
}

static void test_branches_clean_merge(void) {
    strata_repo_t repo;
    strata_rev_id_t base, exp_head, main_head, merged = STRATA_REV_NONE;
    const strata_revision_t *mr = NULL;
    size_t nconf = 99u;
    init_repo(&repo);
    base = make_baseline(&repo);
    stage_ok(&repo, SUCS_SUVMP_ACTION_ALLOCATE, SUCS_SUVMP_REASON_VERSIONED_ALLOC,
             0x00130030u, 0x00130030u, "SHARED BASE GLYPH");
    (void)commit_ok(&repo, 1001u, "shared base");

    assert(strata_branch_create(&repo, "experimental", 12u,
                                STRATA_REV_NONE) == STRATA_OK);
    assert(strata_checkout_branch(&repo, "experimental", 12u) == STRATA_OK);
    stage_ok(&repo, SUCS_SUVMP_ACTION_ALLOCATE, SUCS_SUVMP_REASON_VERSIONED_ALLOC,
             0x00130031u, 0x00130031u, "EXPERIMENTAL GLYPH");
    exp_head = commit_ok(&repo, 1002u, "experimental glyph");

    assert(strata_checkout_branch(&repo, "main", 4u) == STRATA_OK);
    stage_ok(&repo, SUCS_SUVMP_ACTION_ALLOCATE, SUCS_SUVMP_REASON_VERSIONED_ALLOC,
             0x00130032u, 0x00130032u, "MAIN GLYPH");
    main_head = commit_ok(&repo, 1003u, "main glyph");

    assert(strata_merge(&repo, "experimental", 12u, V010, 1004u,
                        "merge experimental", 18u, "strata-test", 11u,
                        s_scratch, SCRATCH_N, NULL, 0u, &nconf,
                        &merged) == STRATA_OK);
    assert(nconf == 0u);
    assert(merged != STRATA_REV_NONE && merged != exp_head && merged != main_head);
    assert(strata_get_revision(&repo, merged, &mr) == STRATA_OK);
    assert(mr->parent_count == 2u);
    assert(mr->parents[0] == main_head && mr->parents[1] == exp_head);
    assert_name_at(&repo, merged, 0x00130031u, "EXPERIMENTAL GLYPH");
    assert_name_at(&repo, merged, 0x00130032u, "MAIN GLYPH");
    assert_name_at(&repo, merged, 0x00130030u, "SHARED BASE GLYPH");
    /* Branch head advanced to the merge revision. */
    assert(strata_current_rev(&repo) == merged);
    (void)base;
    printf("[PASS] test_branches_clean_merge\n");
}

static void test_merge_conflicts(void) {
    strata_repo_t repo;
    strata_rev_id_t base_rev, merged = STRATA_REV_NONE;
    strata_conflict_t confs[4];
    size_t nconf = 0u;
    size_t revs_before;
    init_repo(&repo);
    base_rev = make_baseline(&repo);
    stage_ok(&repo, SUCS_SUVMP_ACTION_ALLOCATE, SUCS_SUVMP_REASON_VERSIONED_ALLOC,
             0x00130040u, 0x00130040u, "BASE NAME");
    (void)commit_ok(&repo, 1001u, "base glyph");

    assert(strata_branch_create(&repo, "legacy-rectifications", 21u,
                                STRATA_REV_NONE) == STRATA_OK);
    assert(strata_checkout_branch(&repo, "legacy-rectifications", 21u) == STRATA_OK);
    stage_ok(&repo, SUCS_SUVMP_ACTION_RENAME, SUCS_SUVMP_REASON_CLARIFICATION,
             0x00130040u, 0x00130040u, "LEFT NAME");
    (void)commit_ok(&repo, 1002u, "left rename");

    assert(strata_checkout_branch(&repo, "main", 4u) == STRATA_OK);
    stage_ok(&repo, SUCS_SUVMP_ACTION_RENAME, SUCS_SUVMP_REASON_CLARIFICATION,
             0x00130040u, 0x00130040u, "RIGHT NAME");
    (void)commit_ok(&repo, 1003u, "right rename");

    revs_before = strata_revision_count(&repo);
    assert(strata_merge(&repo, "legacy-rectifications", 21u, V010, 1004u,
                        "merge left", 10u, "strata-test", 11u,
                        s_scratch, SCRATCH_N, confs, 4u, &nconf,
                        &merged) == STRATA_ERR_CONFLICT);
    assert(nconf == 1u);
    assert(confs[0].cp == 0x00130040u);
    assert(confs[0].kind == STRATA_CONFLICT_RENAME);
    assert(confs[0].left_action == SUCS_SUVMP_ACTION_RENAME);
    assert(confs[0].right_action == SUCS_SUVMP_ACTION_RENAME);
    /* Nothing was committed and current name is unchanged. */
    assert(strata_revision_count(&repo) == revs_before);
    assert_name_at(&repo, strata_current_rev(&repo), 0x00130040u, "RIGHT NAME");

    /* Resolve by staging the chosen outcome, then commit the merge. */
    stage_ok(&repo, SUCS_SUVMP_ACTION_RENAME, SUCS_SUVMP_REASON_CLARIFICATION,
             0x00130040u, 0x00130040u, "RESOLVED NAME");
    assert(strata_commit_merge(&repo, "legacy-rectifications", 21u, V010, 1005u,
                               "merge resolved", 14u, "strata-test", 11u,
                               s_scratch, SCRATCH_N, confs, 4u, &nconf,
                               &merged) == STRATA_OK);
    assert(merged != STRATA_REV_NONE);
    assert_name_at(&repo, merged, 0x00130040u, "RESOLVED NAME");
    (void)base_rev;
    printf("[PASS] test_merge_conflicts\n");
}

static void test_diff_reset_revert(void) {
    strata_repo_t repo;
    strata_rev_id_t base, r1, r2, r3;
    strata_diff_entry_t diffs[8];
    const strata_revision_t *logbuf[8];
    char name_scratch[512];
    int n;
    init_repo(&repo);
    base = make_baseline(&repo);
    stage_ok(&repo, SUCS_SUVMP_ACTION_ALLOCATE, SUCS_SUVMP_REASON_VERSIONED_ALLOC,
             0x00130050u, 0x00130050u, "NAME ONE");
    r1 = commit_ok(&repo, 1001u, "allocate");
    stage_ok(&repo, SUCS_SUVMP_ACTION_RENAME, SUCS_SUVMP_REASON_CLARIFICATION,
             0x00130050u, 0x00130050u, "NAME TWO");
    r2 = commit_ok(&repo, 1002u, "rename");

    n = strata_diff(&repo, base, r2, s_scratch, SCRATCH_N, diffs, 8u);
    assert(n == 1);
    assert(diffs[0].cp == 0x00130050u);
    assert(diffs[0].to_name_length == 8u &&
           memcmp(diffs[0].to_name, "NAME TWO", 8) == 0);
    n = strata_diff(&repo, r1, r2, s_scratch, SCRATCH_N, diffs, 8u);
    assert(n == 1);
    assert(diffs[0].from_name_length == 8u &&
           memcmp(diffs[0].from_name, "NAME ONE", 8) == 0);

    n = strata_log(&repo, r2, logbuf, 8u);
    assert(n == 3);
    assert(logbuf[0]->id == r2 && logbuf[1]->id == r1 && logbuf[2]->id == base);

    /* Revert the rename: new revision, history preserved. */
    r3 = STRATA_REV_NONE;
    assert(strata_revert(&repo, r2, V010, 1003u, "revert rename", 13u,
                         "strata-test", 11u, s_scratch, SCRATCH_N,
                         name_scratch, sizeof(name_scratch), &r3) == STRATA_OK);
    assert_name_at(&repo, r3, 0x00130050u, "NAME ONE");
    assert_name_at(&repo, r2, 0x00130050u, "NAME TWO");

    /* Reset moves the branch pointer without rewriting revisions. */
    assert(strata_reset(&repo, r1) == STRATA_OK);
    assert(strata_current_rev(&repo) == r1);
    assert_name_at(&repo, r2, 0x00130050u, "NAME TWO");
    printf("[PASS] test_diff_reset_revert\n");
}

static void test_tags_and_errors(void) {
    strata_repo_t repo;
    strata_rev_id_t base, got = STRATA_REV_NONE;
    strata_change_t bad;
    init_repo(&repo);
    base = make_baseline(&repo);

    assert(strata_tag_create(&repo, "0.1.0", 5u, base) == STRATA_OK);
    assert(strata_tag_create(&repo, "0.1.0", 5u, base) == STRATA_ERR_DUPLICATE);
    assert(strata_tag_get(&repo, "0.1.0", 5u, &got) == STRATA_OK && got == base);
    assert(strata_tag_delete(&repo, "0.1.0", 5u) == STRATA_OK);
    assert(strata_tag_get(&repo, "0.1.0", 5u, &got) == STRATA_ERR_NOT_FOUND);
    assert(strata_tag_create(&repo, "bad", 3u, 0xDEADBEEFu)
           == STRATA_ERR_INVALID_REV);

    /* Sentinel codepoint can never be staged. */
    memset(&bad, 0, sizeof(bad));
    bad.action = SUCS_SUVMP_ACTION_ALLOCATE;
    bad.reason = SUCS_SUVMP_REASON_VERSIONED_ALLOC;
    bad.source_cp = 0x7FFFFFFFu;
    bad.target_cp = 0x7FFFFFFFu;
    bad.name = "BAD";
    bad.name_length = 3u;
    assert(strata_stage(&repo, &bad) == STRATA_ERR_INVALID_CP);

    /* Rename of an unallocated codepoint stages shape-wise but the
     * commit validation rejects it against the parent revision. */
    stage_ok(&repo, SUCS_SUVMP_ACTION_RENAME, SUCS_SUVMP_REASON_CLARIFICATION,
             0x00130060u, 0x00130060u, "NEVER ALLOCATED");
    assert(strata_commit(&repo, V010, 1001u, "bad rename", 10u, "t", 1u,
                         s_scratch, SCRATCH_N, NULL) == STRATA_ERR_NOT_ALLOCATED);
    assert(strata_status(&repo, NULL, 0u) == 1); /* staged retained */

    /* Tiny scratch cannot even build the parent registry view. */
    {
        strata_repo_t repo2;
        strata_rev_id_t b2;
        sucs_suvmp_rule_t tiny[1];
        init_repo(&repo2);
        b2 = make_baseline(&repo2);
        stage_ok(&repo2, SUCS_SUVMP_ACTION_ALLOCATE,
                 SUCS_SUVMP_REASON_VERSIONED_ALLOC,
                 0x00130061u, 0x00130061u, "GLYPH");
        /* One rule of scratch exactly fits ancestry(0) + staged(1). */
        assert(strata_commit(&repo2, V010, 1001u, "x", 1u, "t", 1u,
                             tiny, 1u, NULL) == STRATA_OK);
        (void)b2;
    }
    printf("[PASS] test_tags_and_errors\n");
}


/* ========================================================================
 * Regression tests for the STRATA audit/repair
 * ======================================================================== */

static void test_init_and_version_rules(void) {
    strata_repo_t empty;
    strata_repo_t repo;
    strata_rev_id_t base = STRATA_REV_NONE;
    strata_change_t c;
    sucs_suvmp_rule_t tiny[1];

    assert(strata_repo_init(NULL, NULL, 0, NULL, 0, NULL, 0, NULL, 0,
                            NULL, 0, NULL, 0) == STRATA_ERR_NULL);
    assert(strata_repo_init(&empty, NULL, 0, NULL, 0, NULL, 0, NULL, 0,
                            NULL, 0, NULL, 0) == STRATA_OK);
    assert(strata_revision_count(&empty) == 0u);
    assert(strata_create_baseline(&empty, 1u, "b", 1u, "a", 1u, NULL)
           == STRATA_ERR_CAPACITY);
    {
        strata_repo_t bad;
        assert(strata_repo_init(&bad, NULL, 1u, NULL, 0, NULL, 0, NULL, 0,
                                NULL, 0, NULL, 0) == STRATA_ERR_NULL);
        assert(strata_repo_init(&bad, s_revs, 1u, NULL, 0, s_pool, 1u,
                                NULL, 0, NULL, 1u, NULL, 1u) == STRATA_ERR_NULL);
        assert(strata_repo_init(&bad, s_revs, (size_t)0x80000000u, s_changes, 1u,
                                s_pool, 1u, s_staged, 1u, s_branches, 1u,
                                s_tags, 1u) == STRATA_ERR_CAPACITY);
    }

    init_repo(&repo);
    assert(strata_create_baseline(&repo, 1u, NULL, 4u, "t", 1u, NULL)
           == STRATA_ERR_INVALID_ARG);
    assert(strata_revision_count(&repo) == 0u); /* no state changed */
    base = make_baseline(&repo);

    /* Empty commit and invalid metadata. */
    assert(strata_commit(&repo, V010, 2u, "x", 1u, "t", 1u,
                         s_scratch, SCRATCH_N, NULL) == STRATA_ERR_INVALID_ARG);
    stage_ok(&repo, SUCS_SUVMP_ACTION_ALLOCATE, SUCS_SUVMP_REASON_VERSIONED_ALLOC,
             0x00130100u, 0x00130100u, "VERSION TEST GLYPH");
    assert(strata_commit(&repo, V010, 2u, NULL, 3u, "t", 1u,
                         s_scratch, SCRATCH_N, NULL) == STRATA_ERR_INVALID_ARG);
    assert(strata_status(&repo, NULL, 0u) == 1); /* staged retained */
    /* Version older than parent is rejected. */
    assert(strata_commit(&repo, SUCS_VERSION_PACK(0u, 0u, 9u), 2u,
                         "old", 3u, "t", 1u, s_scratch, SCRATCH_N, NULL)
           == STRATA_ERR_VERSION);
    assert(strata_status(&repo, NULL, 0u) == 1);
    /* Insufficient scratch: no revision published. */
    assert(strata_commit(&repo, V010, 2u, "tiny", 4u, "t", 1u,
                         tiny, 0u, NULL) == STRATA_ERR_CAPACITY);
    assert(strata_revision_count(&repo) == 1u);
    assert(strata_commit(&repo, V010, 2u, "ok", 2u, "t", 1u,
                         s_scratch, SCRATCH_N, NULL) == STRATA_OK);
    (void)base;
    (void)c;
    printf("[PASS] test_init_and_version_rules\n");
}

static void test_ancestry_log_and_nonexistent_ids(void) {
    strata_repo_t repo;
    strata_rev_id_t base, r1, exp, merged = STRATA_REV_NONE;
    strata_rev_id_t walk_scratch[64];
    const strata_revision_t *logbuf[16];
    size_t nconf = 0u;
    int n;
    init_repo(&repo);
    base = make_baseline(&repo);
    stage_ok(&repo, SUCS_SUVMP_ACTION_ALLOCATE, SUCS_SUVMP_REASON_VERSIONED_ALLOC,
             0x00130110u, 0x00130110u, "ANCESTRY GLYPH");
    r1 = commit_ok(&repo, 1001u, "base glyph");
    assert(strata_branch_create(&repo, "exp", 3u, r1) == STRATA_OK);
    assert(strata_checkout_branch(&repo, "exp", 3u) == STRATA_OK);
    stage_ok(&repo, SUCS_SUVMP_ACTION_ALLOCATE, SUCS_SUVMP_REASON_VERSIONED_ALLOC,
             0x00130111u, 0x00130111u, "BRANCH GLYPH");
    exp = commit_ok(&repo, 1002u, "exp glyph");
    assert(strata_checkout_branch(&repo, "main", 4u) == STRATA_OK);
    stage_ok(&repo, SUCS_SUVMP_ACTION_ALLOCATE,
             SUCS_SUVMP_REASON_VERSIONED_ALLOC,
             0x00130112u, 0x00130112u, "MAIN GLYPH");
    (void)commit_ok(&repo, 1003u, "main glyph");
    assert(strata_merge(&repo, "exp", 3u, V010, 1004u, "merge", 5u,
                        "t", 1u, s_scratch, SCRATCH_N, NULL, 0u,
                        &nconf, &merged) == STRATA_OK);
    assert(nconf == 0u);

    /* Nonexistent IDs are never ancestral, even when equal. */
    assert(!strata_is_ancestor(&repo, 0xDEADBEEFu, 0xDEADBEEFu));
    assert(!strata_is_ancestor(&repo, STRATA_REV_NONE, STRATA_REV_NONE));
    assert(!strata_is_ancestor(&repo, 0xDEADBEEFu, merged));
    assert(!strata_is_ancestor(&repo, base, 0xDEADBEEFu));
    assert(strata_is_ancestor(&repo, base, merged));
    assert(strata_is_ancestor(&repo, r1, merged));
    assert(strata_is_ancestor(&repo, exp, merged));
    assert(strata_is_ancestor_ex(&repo, exp, merged, walk_scratch, 64u));

    /* Log order and count-only queries. */
    n = strata_log(&repo, merged, logbuf, 16u);
    assert(n == 5);
    assert(logbuf[0]->id == merged && logbuf[3]->id == base);
    assert(strata_log(&repo, merged, NULL, 0u) == 5);
    assert(strata_log_ex(&repo, merged, logbuf, 1u, walk_scratch, 64u) == 1);
    assert(strata_log(&repo, 0xDEADBEEFu, logbuf, 16u) == STRATA_ERR_INVALID_REV);
    printf("[PASS] test_ancestry_log_and_nonexistent_ids\n");
}

static void test_diff_queries_and_merge_dag(void) {
    strata_repo_t repo;
    strata_rev_id_t base, r1, r2, merge = STRATA_REV_NONE;
    const strata_revision_t *mr = NULL;
    strata_history_entry_t hist[8];
    strata_diff_entry_t diffs[4];
    sucs_suvmp_resolution_t res;
    size_t nconf = 0u;
    int n;
    init_repo(&repo);
    base = make_baseline(&repo);
    stage_ok(&repo, SUCS_SUVMP_ACTION_ALLOCATE, SUCS_SUVMP_REASON_VERSIONED_ALLOC,
             0x00130120u, 0x00130120u, "DAG GLYPH");
    r1 = commit_ok(&repo, 1001u, "allocate");
    assert(strata_diff(&repo, r1, r1, s_scratch, SCRATCH_N, diffs, 4u) == 0);
    assert(strata_diff(&repo, STRATA_REV_NONE, r1, s_scratch, SCRATCH_N,
                       diffs, 4u) == STRATA_ERR_INVALID_REV);
    assert(strata_diff(&repo, base, r1, s_scratch, SCRATCH_N, NULL, 0u) == 1);
    assert(strata_get_history(&repo, 0x7FFFFFFFu, hist, 8u) == 0u);
    assert(strata_resolve_at(&repo, base, 0x7FFFFFFFu, s_scratch, SCRATCH_N,
                             &res) == STRATA_ERR_INVALID_CP);
    assert(strata_name_at(&repo, base, 0x0041u, s_scratch, SCRATCH_N,
                          NULL, NULL) == STRATA_ERR_NULL);

    /* A delete shows up in the diff as a state change. */
    stage_ok(&repo, SUCS_SUVMP_ACTION_DELETE, SUCS_SUVMP_REASON_DEPRECATED,
             0x00130120u, 0x00130120u, NULL);
    r2 = commit_ok(&repo, 1002u, "delete");
    n = strata_diff(&repo, r1, r2, s_scratch, SCRATCH_N, diffs, 4u);
    assert(n == 1);
    assert(diffs[0].cp == 0x00130120u);
    assert(diffs[0].to_state == SUCS_SUVMP_STATE_DELETED);
    assert(diffs[0].to_name == NULL);

    /* Reset back to r1, branch at r2, and merge: both histories present,
     * no duplicated right-parent changes in the merge revision. */
    assert(strata_reset(&repo, r1) == STRATA_OK);
    assert(strata_branch_create(&repo, "with-delete", 11u, r2) == STRATA_OK);
    stage_ok(&repo, SUCS_SUVMP_ACTION_ALLOCATE,
             SUCS_SUVMP_REASON_VERSIONED_ALLOC,
             0x00130121u, 0x00130121u, "MAIN DAG GLYPH");
    (void)commit_ok(&repo, 1003u, "main dag glyph");
    assert(strata_merge(&repo, "with-delete", 11u, V010, 1004u,
                        "merge delete", 12u, "t", 1u, s_scratch, SCRATCH_N,
                        NULL, 0u, &nconf, &merge) == STRATA_OK);
    assert(nconf == 0u);
    assert(strata_get_revision(&repo, merge, &mr) == STRATA_OK);
    assert(mr->parent_count == 2u && mr->change_count == 0u);
    assert(strata_is_ancestor(&repo, r2, merge));
    assert(!strata_is_allocated_at(&repo, merge, 0x00130120u,
                                   s_scratch, SCRATCH_N));
    assert(strata_get_history(&repo, 0x00130120u, hist, 8u) == 2u);
    printf("[PASS] test_diff_queries_and_merge_dag\n");
}

static void test_revert_sequences_and_failures(void) {
    strata_repo_t repo;
    strata_rev_id_t base, r1, r2, r3, back = STRATA_REV_NONE;
    strata_history_entry_t hist[16];
    char tiny_name[4];
    size_t pool_before;
    init_repo(&repo);
    base = make_baseline(&repo);
    stage_ok(&repo, SUCS_SUVMP_ACTION_ALLOCATE, SUCS_SUVMP_REASON_VERSIONED_ALLOC,
             0x00130130u, 0x00130130u, "NAME A");
    r1 = commit_ok(&repo, 1001u, "allocate");
    stage_ok(&repo, SUCS_SUVMP_ACTION_RENAME, SUCS_SUVMP_REASON_CLARIFICATION,
             0x00130130u, 0x00130130u, "NAME B");
    stage_ok(&repo, SUCS_SUVMP_ACTION_RENAME, SUCS_SUVMP_REASON_CLARIFICATION,
             0x00130130u, 0x00130130u, "NAME C");
    r2 = commit_ok(&repo, 1002u, "rename twice");
    assert_name_at(&repo, r2, 0x00130130u, "NAME C");

    /* Sequential rename inversion: C -> B then B -> A. */
    {
        char nbuf[256];
        assert(strata_revert(&repo, r2, V010, 1003u, "revert renames", 14u,
                             "t", 1u, s_scratch, SCRATCH_N,
                             nbuf, sizeof(nbuf), &back) == STRATA_OK);
    }
    assert_name_at(&repo, back, 0x00130130u, "NAME A");
    assert(strata_get_history(&repo, 0x00130130u, hist, 16u) == 5u);
    assert(hist[2].name_length == 6u &&
           memcmp(hist[2].name, "NAME C", 6) == 0);
    assert(hist[3].name_length == 6u &&
           memcmp(hist[3].name, "NAME B", 6) == 0);
    assert(hist[4].name_length == 6u &&
           memcmp(hist[4].name, "NAME A", 6) == 0);

    /* Reverting after a later commit is allowed and revalidated. */
    stage_ok(&repo, SUCS_SUVMP_ACTION_RENAME, SUCS_SUVMP_REASON_CLARIFICATION,
             0x00130130u, 0x00130130u, "NAME D");
    r3 = commit_ok(&repo, 1004u, "later rename");
    {
        char nbuf[256];
        strata_rev_id_t back2 = STRATA_REV_NONE;
        assert(strata_revert(&repo, r2, V010, 1005u, "revert old", 10u,
                             "t", 1u, s_scratch, SCRATCH_N,
                             nbuf, sizeof(nbuf), &back2) == STRATA_OK);
        assert_name_at(&repo, back2, 0x00130130u, "NAME A");
    }
    assert_name_at(&repo, r3, 0x00130130u, "NAME D");

    /* Invalid targets. */
    assert(strata_revert(&repo, base, V010, 1006u, "x", 1u, "t", 1u,
                         s_scratch, SCRATCH_N, NULL, 0u, NULL)
           == STRATA_ERR_INVALID_ARG);
    {
        const strata_rev_id_t foreign = (strata_rev_id_t)0x123456789ABCDEFULL;
        assert(foreign != base);
        { int dbg = strata_revert(&repo, foreign, V010, 1007u, "x", 1u,
                                  "t", 1u, s_scratch, SCRATCH_N,
                                  NULL, 0u, NULL);
          assert(dbg == STRATA_ERR_INVALID_REV); }
    }
    /* Name-scratch exhaustion must not consume pool capacity or staging. */
    pool_before = repo.name_pool_used;
    { int dbg = strata_revert(&repo, r2, V010, 1008u, "x", 1u, "t", 1u,
                              s_scratch, SCRATCH_N, tiny_name,
                              sizeof(tiny_name), NULL);
      assert(dbg == STRATA_ERR_CAPACITY); }
    assert(repo.name_pool_used == pool_before);
    assert(strata_status(&repo, NULL, 0u) == 0);
    printf("[PASS] test_revert_sequences_and_failures\n");
}

static void test_fast_forward_and_merge_ordering(void) {
    strata_repo_t repo;
    strata_rev_id_t base, main_head, ff_head = STRATA_REV_NONE;
    strata_rev_id_t merged = STRATA_REV_NONE;
    size_t nconf = 0u;
    init_repo(&repo);
    base = make_baseline(&repo);
    stage_ok(&repo, SUCS_SUVMP_ACTION_ALLOCATE, SUCS_SUVMP_REASON_VERSIONED_ALLOC,
             0x00130140u, 0x00130140u, "FF GLYPH");
    main_head = commit_ok(&repo, 1001u, "main advance");
    assert(strata_branch_create(&repo, "ff", 2u, base) == STRATA_OK);
    assert(strata_checkout_branch(&repo, "ff", 2u) == STRATA_OK);
    assert(strata_branch_head(&repo, "ff", 2u, &ff_head) == STRATA_OK);
    assert(ff_head == base);

    /* ff branch is behind main: merge main fast-forwards (no new revision). */
    assert(strata_merge(&repo, "main", 4u, V010, 1002u, "ff", 2u,
                        "t", 1u, s_scratch, SCRATCH_N, NULL, 0u,
                        &nconf, &ff_head) == STRATA_OK);
    assert(nconf == 0u && ff_head == main_head);
    assert(strata_current_rev(&repo) == main_head);
    assert(strata_revision_count(&repo) == 2u);

    /* Already up to date is a no-op. */
    assert(strata_merge(&repo, "main", 4u, V010, 1003u, "noop", 4u,
                        "t", 1u, s_scratch, SCRATCH_N, NULL, 0u,
                        &nconf, &merged) == STRATA_OK);
    assert(merged == main_head);
    assert(strata_revision_count(&repo) == 2u);

    /* Merge older than either parent is rejected. */
    assert(strata_branch_create(&repo, "old-merge", 9u, base) == STRATA_OK);
    stage_ok(&repo, SUCS_SUVMP_ACTION_ALLOCATE, SUCS_SUVMP_REASON_VERSIONED_ALLOC,
             0x00130141u, 0x00130141u, "OLD MERGE GLYPH");
    assert(strata_commit(&repo, SUCS_VERSION_PACK(0u, 2u, 0u), 1004u,
                         "advance", 7u, "t", 1u, s_scratch, SCRATCH_N, NULL)
           == STRATA_OK);
    assert(strata_checkout_branch(&repo, "old-merge", 9u) == STRATA_OK);
    assert(strata_merge(&repo, "ff", 2u, SUCS_VERSION_PACK(0u, 1u, 0u),
                        1005u, "bad", 3u, "t", 1u, s_scratch, SCRATCH_N,
                        NULL, 0u, &nconf, &merged) == STRATA_ERR_VERSION);
    assert(strata_revision_count(&repo) == 3u);
    printf("[PASS] test_fast_forward_and_merge_ordering\n");
}

static void test_capacity_and_null_arguments(void) {
    strata_repo_t repo;
    strata_rev_id_t base, rev = STRATA_REV_NONE;
    strata_change_t c;
    init_repo(&repo);
    base = make_baseline(&repo);

    memset(&c, 0, sizeof(c));
    c.action = SUCS_SUVMP_ACTION_ALLOCATE;
    c.reason = SUCS_SUVMP_REASON_VERSIONED_ALLOC;
    c.source_cp = 0x00130150u;
    c.target_cp = 0x00130150u;
    c.name = "CAP GLYPH";
    c.name_length = 9u;
    assert(strata_stage(&repo, NULL) == STRATA_ERR_NULL);
    assert(strata_branch_create(&repo, NULL, 3u, base) == STRATA_ERR_INVALID_ARG);
    assert(strata_branch_create(&repo, "x", 0u, base) == STRATA_ERR_INVALID_ARG);
    assert(strata_tag_create(&repo, NULL, 3u, base) == STRATA_ERR_INVALID_ARG);
    assert(strata_checkout_branch(&repo, "missing", 7u) == STRATA_ERR_NOT_FOUND);
    assert(strata_checkout(&repo, 0xDEADBEEFu) == STRATA_ERR_INVALID_REV);
    assert(strata_reset(&repo, 0xDEADBEEFu) == STRATA_ERR_INVALID_REV);
    assert(strata_get_revision(&repo, base, NULL) == STRATA_ERR_NULL);
    assert(strata_status(NULL, NULL, 0u) == STRATA_ERR_NULL);

    /* Zero capacity staged area. */
    {
        strata_repo_t nocap;
        assert(strata_repo_init(&nocap, s_revs, 64, s_changes, 256, s_pool, 16384,
                                NULL, 0u, s_branches, 8, s_tags, 8) == STRATA_OK);
        assert(strata_stage(&nocap, &c) == STRATA_ERR_CAPACITY);
    }
    /* Name pool exhaustion leaves staging untouched. */
    {
        strata_repo_t tiny;
        assert(strata_repo_init(&tiny, s_revs, 64, s_changes, 256, s_pool, 4u,
                                s_staged, 32, s_branches, 8, s_tags, 8) == STRATA_OK);
        assert(strata_create_baseline(&tiny, 1u, "b", 1u, "t", 1u, NULL) == STRATA_OK);
        assert(strata_stage(&tiny, &c) == STRATA_ERR_CAPACITY);
        assert(strata_status(&tiny, NULL, 0u) == 0);
    }
    /* Revision pool exhaustion retains staged changes. */
    {
        strata_repo_t full;
        assert(strata_repo_init(&full, s_revs, 1u, s_changes, 256, s_pool, 16384,
                                s_staged, 32, s_branches, 8, s_tags, 8) == STRATA_OK);
        assert(strata_create_baseline(&full, 1u, "b", 1u, "t", 1u, NULL) == STRATA_OK);
        assert(strata_stage(&full, &c) == STRATA_OK);
        assert(strata_commit(&full, V010, 2u, "x", 1u, "t", 1u,
                             s_scratch, SCRATCH_N, &rev) == STRATA_ERR_CAPACITY);
        assert(strata_status(&full, NULL, 0u) == 1);
        assert(rev == STRATA_REV_NONE);
    }
    /* Tag capacity exhaustion. */
    {
        strata_repo_t tagsfull;
        strata_revision_t tr[2];
        strata_tag_t tt[1];
        strata_rev_id_t tbase = STRATA_REV_NONE;
        assert(strata_repo_init(&tagsfull, tr, 2, s_changes, 256, s_pool, 16384,
                                s_staged, 32, s_branches, 8, tt, 1u) == STRATA_OK);
        assert(strata_create_baseline(&tagsfull, 1u, "b", 1u, "t", 1u,
                                      &tbase) == STRATA_OK);
        assert(strata_tag_create(&tagsfull, "t1", 2u, tbase) == STRATA_OK);
        assert(strata_tag_create(&tagsfull, "t2", 2u, tbase) == STRATA_ERR_CAPACITY);
    }
    printf("[PASS] test_capacity_and_null_arguments\n");
}

int main(void) {
    printf("--- Running STRATA (Character Version Control) Tests ---\n");
    test_baseline_and_queries();
    test_allocate_rename_history();
    test_relocate_merge_delete();
    test_branches_clean_merge();
    test_merge_conflicts();
    test_diff_reset_revert();
    test_tags_and_errors();
    test_init_and_version_rules();
    test_ancestry_log_and_nonexistent_ids();
    test_diff_queries_and_merge_dag();
    test_revert_sequences_and_failures();
    test_fast_forward_and_merge_ordering();
    test_capacity_and_null_arguments();
    printf("--- ALL STRATA TESTS PASSED ---\n");
    return 0;
}
