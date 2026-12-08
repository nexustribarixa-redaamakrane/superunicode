/**
 * @file strata_inspector.c
 * @brief STRATA revision-history snapshot inspector (SUAS-023)
 *
 * Reads a repository snapshot produced by strata_serialize() and prints its
 * log, revisions, diffs, pending changes, branches and tags. The library
 * itself performs no file I/O and no allocation; this host tool owns fixed
 * caller buffers (no malloc) and uses stdio only to move bytes in and out.
 *
 * Usage:
 *   strata_inspector <snapshot.strata> info
 *   strata_inspector <snapshot.strata> log
 *   strata_inspector <snapshot.strata> show [ref]
 *   strata_inspector <snapshot.strata> diff <from> [to]
 *   strata_inspector <snapshot.strata> status
 *   strata_inspector <snapshot.strata> branches
 *   strata_inspector <snapshot.strata> tags
 *   strata_inspector --write-demo <snapshot.strata>
 *   strata_inspector --selftest
 *
 * A ref is HEAD, a branch name, a tag name, a full 64-bit hex revision id,
 * or an unambiguous hex prefix (optionally 0x-prefixed).
 */

#include <stdio.h>
#include <string.h>
#include <stdint.h>

#include "strata/strata.h"
#include "strata/strata_persist.h"

#define INSP_REVS      4096u
#define INSP_CHANGES   16384u
#define INSP_POOL      (1024u * 1024u)
#define INSP_STAGED    256u
#define INSP_BRANCHES  64u
#define INSP_TAGS      64u
#define INSP_RULES     16384u
#define INSP_WALK      8192u
#define INSP_FILE      (8u * 1024u * 1024u)

static strata_revision_t  g_revs[INSP_REVS];
static strata_change_t    g_changes[INSP_CHANGES];
static char               g_pool[INSP_POOL];
static strata_change_t    g_staged[INSP_STAGED];
static strata_branch_t    g_branches[INSP_BRANCHES];
static strata_tag_t       g_tags[INSP_TAGS];
static sucs_suvmp_rule_t  g_rules[INSP_RULES];
static strata_rev_id_t    g_walk[INSP_WALK];
static unsigned char      g_file[INSP_FILE];

static strata_scratch_t scratch(void) {
    strata_scratch_t s;
    s.rules = g_rules;
    s.rule_capacity = INSP_RULES;
    s.walk = g_walk;
    s.walk_capacity = INSP_WALK;
    return s;
}

static void init_repo(strata_repo_t *repo) {
    int e = strata_repo_init(repo, g_revs, INSP_REVS, g_changes, INSP_CHANGES,
                             g_pool, INSP_POOL, g_staged, INSP_STAGED,
                             g_branches, INSP_BRANCHES, g_tags, INSP_TAGS);
    if (e != STRATA_OK) {
        fprintf(stderr, "error: repository init failed (%d)\n", e);
    }
}

static void print_slice(const char *s, uint16_t len) {
    uint16_t i;
    if (s == NULL) {
        printf("(none)");
        return;
    }
    for (i = 0u; i < len; i++) putchar((unsigned char)s[i]);
}

static void print_id(strata_rev_id_t id) {
    if (id == STRATA_REV_NONE) {
        printf("(root)");
    } else {
        printf("%016llx", (unsigned long long)id);
    }
}

static void print_version(sucs_version_t v) {
    printf("%u.%u.%u", (unsigned)SUCS_VERSION_MAJOR(v),
           (unsigned)SUCS_VERSION_MINOR(v), (unsigned)SUCS_VERSION_PATCH(v));
}

static void print_change(const strata_change_t *c, size_t index) {
    printf("  [%u] %-8s %-16s U+%04lX", (unsigned)index,
           sucs_suvmp_action_name(c->action),
           sucs_suvmp_reason_name(c->reason),
           (unsigned long)c->source_cp);
    if (c->target_cp != c->source_cp) {
        printf(" -> U+%04lX", (unsigned long)c->target_cp);
    }
    if (c->name != NULL) {
        printf(" \"");
        print_slice(c->name, c->name_length);
        printf("\"");
    }
    printf("\n");
}

static void print_revision_summary(const strata_revision_t *r) {
    print_id(r->id);
    printf("  v");
    print_version(r->version);
    printf("  ");
    print_slice(r->author, r->author_length);
    printf("  ");
    print_slice(r->message, r->message_length);
    printf("\n");
}

static void lower_copy(char *dst, size_t cap, const char *src) {
    size_t i = 0u;
    if (cap == 0u) return;
    while (src[i] != '\0' && i + 1u < cap) {
        char ch = src[i];
        if (ch >= 'A' && ch <= 'F') ch = (char)(ch - 'A' + 'a');
        dst[i] = ch;
        i++;
    }
    dst[i] = '\0';
}

/* Resolves HEAD/@, tags, branches, full hex ids and unique hex prefixes. */
static int resolve_ref(const strata_repo_t *repo, const char *ref,
                       strata_rev_id_t *out) {
    size_t i, n;
    char want[32];
    if (repo == NULL || ref == NULL || out == NULL) return STRATA_ERR_NULL;
    if (strcmp(ref, "HEAD") == 0 || strcmp(ref, "@") == 0 ||
        strcmp(ref, "head") == 0) {
        if (repo->current_rev == STRATA_REV_NONE) return STRATA_ERR_NOT_FOUND;
        *out = repo->current_rev;
        return STRATA_OK;
    }
    n = strlen(ref);
    if (n > 2u && ref[0] == '0' && (ref[1] == 'x' || ref[1] == 'X')) {
        ref += 2;
        n -= 2u;
    }
    if (n == 0u || n > 16u) return STRATA_ERR_INVALID_ARG;
    lower_copy(want, sizeof(want), ref);
    for (i = 0u; i < n; i++) {
        char ch = want[i];
        if (!((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f'))) {
            break;
        }
    }
    if (i == n) {
        strata_rev_id_t match = STRATA_REV_NONE;
        size_t hits = 0u, k;
        for (k = 0u; k < repo->rev_count; k++) {
            char hex[17];
            snprintf(hex, sizeof(hex), "%016llx",
                     (unsigned long long)repo->revisions[k].id);
            if (strncmp(hex, want, n) == 0) {
                match = repo->revisions[k].id;
                hits++;
            }
        }
        if (hits == 1u) {
            *out = match;
            return STRATA_OK;
        }
        if (hits > 1u) return STRATA_ERR_INVALID_ARG; /* ambiguous prefix */
    }
    if (strata_tag_get(repo, ref, (uint16_t)n, out) == STRATA_OK) {
        return STRATA_OK;
    }
    if (strata_branch_head(repo, ref, (uint16_t)n, out) == STRATA_OK) {
        return STRATA_OK;
    }
    return STRATA_ERR_NOT_FOUND;
}

static int run_info(const strata_repo_t *repo) {
    printf("repository: %u revisions, %u changes, %u pending\n",
           (unsigned)repo->rev_count, (unsigned)repo->change_count,
           (unsigned)repo->staged_count);
    printf("  name pool: %u / %u bytes\n",
           (unsigned)repo->name_pool_used, (unsigned)repo->name_pool_capacity);
    printf("  baseline:  %s\n", repo->has_baseline ? "yes" : "no");
    printf("  HEAD:      ");
    print_id(repo->current_rev);
    if (repo->current_branch == STRATA_NO_BRANCH) {
        printf("  (detached)\n");
    } else {
        printf("  branch ");
        print_slice(repo->branches[repo->current_branch].name,
                    repo->branches[repo->current_branch].name_length);
        printf("\n");
    }
    return 0;
}

static int run_log(const strata_repo_t *repo) {
    static const strata_revision_t *out[INSP_REVS];
    int n = strata_log_ex(repo, repo->current_rev, out, INSP_REVS,
                          g_walk, INSP_WALK);
    int i;
    if (n < 0) {
        fprintf(stderr, "error: log failed (%d)\n", n);
        return 1;
    }
    printf("log from ");
    print_id(repo->current_rev);
    printf(" (%d revision%s)\n", n, n == 1 ? "" : "s");
    for (i = 0; i < n && i < (int)INSP_REVS; i++) {
        printf("  ");
        print_revision_summary(out[i]);
    }
    return 0;
}

static int run_show(const strata_repo_t *repo, const char *ref) {
    strata_rev_id_t id;
    const strata_revision_t *r;
    int e;
    size_t i;
    if (ref == NULL) ref = "HEAD";
    e = resolve_ref(repo, ref, &id);
    if (e != STRATA_OK) {
        fprintf(stderr, "error: cannot resolve '%s' (%d)\n", ref, e);
        return 1;
    }
    e = strata_get_revision(repo, id, &r);
    if (e != STRATA_OK) {
        fprintf(stderr, "error: revision lookup failed (%d)\n", e);
        return 1;
    }
    printf("revision ");
    print_id(r->id);
    printf("\n  version:   ");
    print_version(r->version);
    printf("\n  timestamp: %llu\n  parents:  ", (unsigned long long)r->timestamp);
    if (r->parent_count == 0u) {
        printf("(none, baseline)");
    } else {
        uint8_t p;
        for (p = 0u; p < r->parent_count; p++) {
            if (p > 0u) printf(" ");
            print_id(r->parents[p]);
        }
    }
    printf("\n  author:    ");
    print_slice(r->author, r->author_length);
    printf("\n  message:   ");
    print_slice(r->message, r->message_length);
    printf("\n  changes:   %u\n", (unsigned)r->change_count);
    for (i = 0u; i < r->change_count; i++) {
        print_change(&repo->changes[r->change_offset + i], i);
    }
    return 0;
}

static int run_diff(const strata_repo_t *repo, const char *from_ref,
                    const char *to_ref) {
    strata_rev_id_t from_id, to_id;
    static strata_diff_entry_t entries[INSP_CHANGES];
    strata_scratch_t s = scratch();
    int e, n, i;
    if (to_ref == NULL) to_ref = "HEAD";
    e = resolve_ref(repo, from_ref, &from_id);
    if (e != STRATA_OK) {
        fprintf(stderr, "error: cannot resolve '%s' (%d)\n", from_ref, e);
        return 1;
    }
    e = resolve_ref(repo, to_ref, &to_id);
    if (e != STRATA_OK) {
        fprintf(stderr, "error: cannot resolve '%s' (%d)\n", to_ref, e);
        return 1;
    }
    n = strata_diff_ex(repo, from_id, to_id, &s, entries, INSP_CHANGES);
    if (n < 0) {
        fprintf(stderr, "error: diff failed (%d)\n", n);
        return 1;
    }
    printf("diff ");
    print_id(from_id);
    printf("..");
    print_id(to_id);
    printf(" (%d changed codepoint%s)\n", n, n == 1 ? "" : "s");
    for (i = 0; i < n && i < (int)INSP_CHANGES; i++) {
        const strata_diff_entry_t *d = &entries[i];
        printf("  U+%04lX  %s -> %s  \"", (unsigned long)d->cp,
               sucs_suvmp_state_name(d->from_state),
               sucs_suvmp_state_name(d->to_state));
        print_slice(d->from_name, d->from_name_length);
        printf("\" -> \"");
        print_slice(d->to_name, d->to_name_length);
        printf("\"\n");
    }
    return 0;
}

static int run_status(const strata_repo_t *repo) {
    static strata_change_t out[INSP_STAGED];
    int n = strata_status(repo, out, INSP_STAGED);
    int i;
    if (n < 0) {
        fprintf(stderr, "error: status failed (%d)\n", n);
        return 1;
    }
    printf("%d pending change%s\n", n, n == 1 ? "" : "s");
    for (i = 0; i < n && i < (int)INSP_STAGED; i++) {
        print_change(&out[i], (size_t)i);
    }
    return 0;
}

static int run_branches(const strata_repo_t *repo) {
    size_t i;
    printf("%u branch%s\n", (unsigned)repo->branch_count,
           repo->branch_count == 1u ? "" : "es");
    for (i = 0u; i < repo->branch_count; i++) {
        printf("  %c ", i == repo->current_branch ? '*' : ' ');
        print_slice(repo->branches[i].name, repo->branches[i].name_length);
        printf("  ");
        print_id(repo->branches[i].head);
        printf("\n");
    }
    return 0;
}

static int run_tags(const strata_repo_t *repo) {
    size_t i;
    printf("%u tag%s\n", (unsigned)repo->tag_count,
           repo->tag_count == 1u ? "" : "s");
    for (i = 0u; i < repo->tag_count; i++) {
        printf("  ");
        print_slice(repo->tags[i].name, repo->tags[i].name_length);
        printf("  ");
        print_id(repo->tags[i].rev);
        printf("\n");
    }
    return 0;
}

static int save_repo(const char *path, const strata_repo_t *repo) {
    size_t need = 0u;
    FILE *f;
    int e = strata_serialize(repo, g_file, INSP_FILE, &need);
    if (e != STRATA_OK) {
        fprintf(stderr, "error: serialize failed (%d)\n", e);
        return 1;
    }
    f = fopen(path, "wb");
    if (f == NULL) {
        fprintf(stderr, "error: cannot open '%s' for writing\n", path);
        return 1;
    }
    if (fwrite(g_file, 1u, need, f) != need) {
        fprintf(stderr, "error: short write to '%s'\n", path);
        fclose(f);
        return 1;
    }
    fclose(f);
    printf("wrote %u bytes to %s\n", (unsigned)need, path);
    return 0;
}

static int load_repo(const char *path, strata_repo_t *repo) {
    FILE *f;
    long size;
    int e;
    f = fopen(path, "rb");
    if (f == NULL) {
        fprintf(stderr, "error: cannot open '%s'\n", path);
        return 1;
    }
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        fprintf(stderr, "error: seek failed\n");
        return 1;
    }
    size = ftell(f);
    if (size <= 0 || (size_t)size > INSP_FILE) {
        fclose(f);
        fprintf(stderr, "error: invalid or oversized snapshot\n");
        return 1;
    }
    rewind(f);
    if (fread(g_file, 1u, (size_t)size, f) != (size_t)size) {
        fclose(f);
        fprintf(stderr, "error: short read from '%s'\n", path);
        return 1;
    }
    fclose(f);
    init_repo(repo);
    e = strata_deserialize(g_file, (size_t)size, repo);
    if (e != STRATA_OK) {
        fprintf(stderr, "error: deserialize failed (%d)\n", e);
        return 1;
    }
    return 0;
}

static void stage_demo(strata_repo_t *repo, sucs_suvmp_action_t action,
                       sucs_char_t cp, sucs_char_t target, const char *name) {
    strata_change_t c;
    int e;
    memset(&c, 0, sizeof(c));
    c.action = action;
    c.reason = SUCS_SUVMP_REASON_VERSIONED_ALLOC;
    c.source_cp = cp;
    c.target_cp = target;
    if (name != NULL) {
        c.name = name;
        c.name_length = (uint16_t)strlen(name);
    }
    e = strata_stage(repo, &c);
    if (e != STRATA_OK) fprintf(stderr, "error: stage failed (%d)\n", e);
}

/* Builds a small deterministic repository used by --write-demo/--selftest. */
static void build_demo(strata_repo_t *repo) {
    strata_scratch_t s = scratch();
    strata_rev_id_t base = STRATA_REV_NONE;
    strata_rev_id_t first = STRATA_REV_NONE;
    strata_rev_id_t head = STRATA_REV_NONE;
    int e;
    init_repo(repo);
    e = strata_create_baseline(repo, 1000u, "0.1.0 baseline", 14u,
                               "strata-demo", 11u, &base);
    if (e != STRATA_OK) fprintf(stderr, "error: baseline failed (%d)\n", e);
    stage_demo(repo, SUCS_SUVMP_ACTION_ALLOCATE, 0x00130000u, 0x00130000u,
               "DEMO GLYPH");
    e = strata_commit_ex(repo, SUCS_VERSION_0_1_0, 1001u,
                         "Allocate demo glyph", 19u, "strata-demo", 11u,
                         &s, &first);
    if (e != STRATA_OK) fprintf(stderr, "error: commit failed (%d)\n", e);
    stage_demo(repo, SUCS_SUVMP_ACTION_RENAME, 0x00130000u, 0x00130000u,
               "DEMO GLYPH RENAMED");
    e = strata_commit_ex(repo, SUCS_VERSION_0_1_0, 1002u,
                         "Rename demo glyph", 17u, "strata-demo", 11u,
                         &s, &head);
    if (e != STRATA_OK) fprintf(stderr, "error: commit failed (%d)\n", e);
    e = strata_branch_create(repo, "exp", 3u, first);
    if (e != STRATA_OK) fprintf(stderr, "error: branch failed (%d)\n", e);
    e = strata_tag_create(repo, "0.1.0", 5u, base);
    if (e != STRATA_OK) fprintf(stderr, "error: tag failed (%d)\n", e);
    (void)head;
}

static int selftest(void) {
    static const char *path = "strata_inspector_selftest.tmp";
    strata_repo_t repo;
    strata_diff_entry_t diffs[8];
    strata_scratch_t s = scratch();
    strata_rev_id_t id;
    int e, n;

    printf("--- STRATA inspector selftest ---\n");
    build_demo(&repo);
    if (repo.rev_count != 3u || repo.branch_count != 2u ||
        repo.tag_count != 1u) {
        fprintf(stderr, "error: demo repository shape is wrong\n");
        return 1;
    }
    if (save_repo(path, &repo) != 0) return 1;
    init_repo(&repo);
    if (load_repo(path, &repo) != 0) {
        remove(path);
        return 1;
    }
    remove(path);
    if (repo.rev_count != 3u) {
        fprintf(stderr, "error: round-trip lost revisions\n");
        return 1;
    }
    if (resolve_ref(&repo, "HEAD", &id) != STRATA_OK) {
        fprintf(stderr, "error: HEAD did not resolve\n");
        return 1;
    }
    if (resolve_ref(&repo, "0.1.0", &id) != STRATA_OK ||
        id != repo.revisions[0].id) {
        fprintf(stderr, "error: tag did not resolve to baseline\n");
        return 1;
    }
    if (resolve_ref(&repo, "exp", &id) != STRATA_OK ||
        id != repo.revisions[1].id) {
        fprintf(stderr, "error: branch did not resolve to first commit\n");
        return 1;
    }
    n = strata_diff_ex(&repo, repo.revisions[0].id, repo.revisions[2].id,
                       &s, diffs, 8u);
    if (n != 1 || diffs[0].cp != 0x00130000u ||
        diffs[0].to_name_length != 18u ||
        memcmp(diffs[0].to_name, "DEMO GLYPH RENAMED", 18u) != 0) {
        fprintf(stderr, "error: unexpected demo diff (%d)\n", n);
        return 1;
    }
    if (run_info(&repo) != 0 || run_log(&repo) != 0 ||
        run_show(&repo, "HEAD") != 0 || run_show(&repo, "0.1.0") != 0 ||
        run_diff(&repo, "0.1.0", "HEAD") != 0 ||
        run_status(&repo) != 0 || run_branches(&repo) != 0 ||
        run_tags(&repo) != 0) {
        return 1;
    }
    stage_demo(&repo, SUCS_SUVMP_ACTION_DELETE, 0x00130000u, 0x00130000u,
               NULL);
    e = strata_status(&repo, NULL, 0u);
    if (e != 1) {
        fprintf(stderr, "error: expected one pending change (%d)\n", e);
        return 1;
    }
    if (run_status(&repo) != 0) return 1;
    printf("[PASS] strata_inspector selftest\n");
    return 0;
}

static void usage(const char *prog) {
    fprintf(stderr,
            "usage: %s <snapshot.strata> <command> [args]\n"
            "       %s --write-demo <snapshot.strata>\n"
            "       %s --selftest\n"
            "commands: info log show [ref] diff <from> [to] status branches tags\n",
            prog, prog, prog);
}

int main(int argc, char **argv) {
    strata_repo_t repo;
    const char *cmd;
    if (argc < 2) {
        usage(argv[0]);
        return 1;
    }
    if (strcmp(argv[1], "--selftest") == 0) return selftest();
    if (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
        usage(argv[0]);
        return 0;
    }
    if (strcmp(argv[1], "--write-demo") == 0) {
        if (argc < 3) {
            usage(argv[0]);
            return 1;
        }
        build_demo(&repo);
        return save_repo(argv[2], &repo);
    }
    if (argc < 3) {
        usage(argv[0]);
        return 1;
    }
    if (load_repo(argv[1], &repo) != 0) return 1;
    cmd = argv[2];
    if (strcmp(cmd, "info") == 0) return run_info(&repo);
    if (strcmp(cmd, "log") == 0) return run_log(&repo);
    if (strcmp(cmd, "show") == 0) {
        return run_show(&repo, argc > 3 ? argv[3] : NULL);
    }
    if (strcmp(cmd, "diff") == 0) {
        if (argc < 4) {
            fprintf(stderr, "error: diff needs a start revision\n");
            return 1;
        }
        return run_diff(&repo, argv[3], argc > 4 ? argv[4] : NULL);
    }
    if (strcmp(cmd, "status") == 0) return run_status(&repo);
    if (strcmp(cmd, "branches") == 0) return run_branches(&repo);
    if (strcmp(cmd, "tags") == 0) return run_tags(&repo);
    fprintf(stderr, "error: unknown command '%s'\n", cmd);
    usage(argv[0]);
    return 1;
}
