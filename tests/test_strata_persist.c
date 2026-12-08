#include <stdio.h>
#undef NDEBUG
#include <assert.h>
#include <string.h>
#include "strata/strata.h"
#include "strata/strata_persist.h"

/* Persistence round-trip tests: caller buffers only, deterministic bytes. */

#define REVS 8u
#define CHGS 16u
#define POOL 4096u
#define STG 4u
#define BR 4u
#define TAG 4u
#define SCRATCH 64u

static strata_revision_t r1[REVS], r2[REVS];
static strata_change_t c1[CHGS], c2[CHGS];
static char p1[POOL], p2[POOL];
static strata_change_t s1[STG], s2[STG];
static strata_branch_t b1[BR], b2[BR];
static strata_tag_t t1[TAG], t2[TAG];
static sucs_suvmp_rule_t rules[SCRATCH];
static unsigned char buf[16384], buf2[16384];

#define V010 SUCS_VERSION_0_1_0

static void init(strata_repo_t *r, strata_revision_t *rv,
                 strata_change_t *ch, char *pool, strata_change_t *st,
                 strata_branch_t *br, strata_tag_t *tg) {
    assert(strata_repo_init(r, rv, REVS, ch, CHGS, pool, POOL, st, STG,
                            br, BR, tg, TAG) == STRATA_OK);
}

static strata_rev_id_t baseline(strata_repo_t *r) {
    strata_rev_id_t id = STRATA_REV_NONE;
    assert(strata_create_baseline(r, 1000u, "0.1.0 baseline", 14u,
                                  "persist-test", 12u, &id) == STRATA_OK);
    return id;
}

static void stage_alloc(strata_repo_t *r, sucs_char_t cp, const char *name) {
    strata_change_t c;
    memset(&c, 0, sizeof(c));
    c.action = SUCS_SUVMP_ACTION_ALLOCATE;
    c.reason = SUCS_SUVMP_REASON_VERSIONED_ALLOC;
    c.source_cp = cp;
    c.target_cp = cp;
    c.name = name;
    c.name_length = (uint16_t)strlen(name);
    assert(strata_stage(r, &c) == STRATA_OK);
}

int main(void) {
    strata_repo_t a, b;
    strata_rev_id_t base, rA, rB, head;
    strata_rev_id_t walk[64];
    strata_scratch_t sc;
    size_t need = 0u, need2 = 0u;
    const char *nm = NULL;
    uint16_t len = 0u;

    printf("--- Running STRATA Persistence Tests ---\n");
    init(&a, r1, c1, p1, s1, b1, t1);
    base = baseline(&a);
    stage_alloc(&a, 0x00132000u, "PERSIST GLYPH A");
    assert(strata_commit_ex(&a, V010, 1001u, "first", 5u, "author", 6u,
                            &(strata_scratch_t){rules, SCRATCH, walk, 64u},
                            &rA) == STRATA_OK);
    stage_alloc(&a, 0x00132001u, "PERSIST GLYPH B");
    assert(strata_commit_ex(&a, V010, 1002u, "second", 6u, "author", 6u,
                            &(strata_scratch_t){rules, SCRATCH, walk, 64u},
                            &rB) == STRATA_OK);
    assert(strata_branch_create(&a, "exp", 3u, rA) == STRATA_OK);
    assert(strata_tag_create(&a, "0.1.0", 5u, base) == STRATA_OK);

    /* Size-only query, capacity failure, then real serialization. */
    assert(strata_serialize(&a, NULL, 0u, &need) == STRATA_OK);
    assert(need > 0u && need < sizeof(buf));
    assert(strata_serialize(&a, buf, need - 1u, &need2) ==
           STRATA_ERR_CAPACITY);
    assert(need2 == need);
    assert(strata_serialize(&a, buf, sizeof(buf), &need2) == STRATA_OK);
    assert(need2 == need);

    /* Deserialize into a fresh repository and compare. */
    init(&b, r2, c2, p2, s2, b2, t2);
    assert(strata_deserialize(buf, need, &b) == STRATA_OK);
    assert(strata_revision_count(&b) == strata_revision_count(&a));
    assert(strata_current_rev(&b) == rB);
    assert(strata_tag_get(&b, "0.1.0", 5u, &head) == STRATA_OK && head == base);

    sc.rules = rules; sc.rule_capacity = SCRATCH;
    sc.walk = walk; sc.walk_capacity = 64u;
    assert(strata_name_at_ex(&b, rA, 0x00132000u, &sc, &nm, &len) == STRATA_OK);
    assert(len == 15u && memcmp(nm, "PERSIST GLYPH A", 15) == 0);
    assert(strata_name_at_ex(&b, base, 0x00132000u, &sc, &nm, &len) == STRATA_OK);
    assert(nm == NULL && len == 0u);

    /* Serialization is deterministic for a given repository state. */
    assert(strata_serialize(&b, buf2, sizeof(buf2), &need2) == STRATA_OK);
    assert(need2 == need);
    memset(buf, 0xAA, need);
    assert(strata_serialize(&b, buf, sizeof(buf), &need2) == STRATA_OK);
    assert(need2 == need && memcmp(buf, buf2, need) == 0);

    /* Insufficient target capacities are rejected before mutation. */
    {
        strata_repo_t small;
        strata_revision_t rv[2];
        strata_change_t ch[2];
        char pool[8];
        assert(strata_repo_init(&small, rv, 2, ch, 2, pool, 8, s2, STG,
                                b2, BR, t2, TAG) == STRATA_OK);
        assert(strata_deserialize(buf, need, &small) == STRATA_ERR_CAPACITY);
        assert(strata_revision_count(&small) == 0u);
    }
    /* Malformed input is rejected without changing the target. */
    {
        unsigned char bad[64];
        memset(bad, 0, sizeof(bad));
        assert(strata_deserialize(bad, sizeof(bad), &a) ==
               STRATA_ERR_INVALID_ARG);
        assert(strata_deserialize(buf, need - 1u, &a) ==
               STRATA_ERR_INVALID_ARG);
        assert(strata_revision_count(&a) == 3u);
    }
    /* Branch/tag names survived rebasing. */
    assert(strata_branch_head(&b, "exp", 3u, &head) == STRATA_OK);
    assert(head == rA);
    printf("[PASS] test_strata_persist\n");
    return 0;
}
