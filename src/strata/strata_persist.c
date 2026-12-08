#include "strata/strata_persist.h"

/* Freestanding persistence: explicit little-endian byte packing, no libc,
 * no allocation, no file I/O.
 *
 * Strings are borrowed from callers, so they commonly live outside the
 * repository name pool. Serialization appends every such string to the pool
 * section in a fixed order (revision message, revision author, change name,
 * branch name, tag name) and rebases the stored offsets onto the resulting
 * combined pool. Offsets are 1-based: 0 means NULL, because a pooled string
 * can legitimately start at offset 0.
 *
 * Deserialization validates the complete snapshot before touching the
 * repository, so a malformed or undersized input leaves it unchanged. */

static void put_u16(unsigned char *p, uint16_t v) {
    p[0] = (unsigned char)(v & 0xFFu);
    p[1] = (unsigned char)((v >> 8) & 0xFFu);
}

static uint16_t get_u16(const unsigned char *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static void put_u32(unsigned char *p, uint32_t v) {
    uint32_t i;
    for (i = 0u; i < 4u; i++) {
        p[i] = (unsigned char)((v >> (8u * i)) & 0xFFu);
    }
}

static uint32_t get_u32(const unsigned char *p) {
    uint32_t v = 0u;
    uint32_t i;
    for (i = 0u; i < 4u; i++) {
        v |= (uint32_t)p[i] << (8u * i);
    }
    return v;
}

static void put_u64(unsigned char *p, uint64_t v) {
    uint32_t i;
    for (i = 0u; i < 8u; i++) {
        p[i] = (unsigned char)((v >> (8u * i)) & 0xFFu);
    }
}

static uint64_t get_u64(const unsigned char *p) {
    uint64_t v = 0u;
    uint32_t i;
    for (i = 0u; i < 8u; i++) {
        v |= (uint64_t)p[i] << (8u * i);
    }
    return v;
}

#define STRATA_HEADER_SIZE 41u
#define STRATA_REV_SIZE    57u
#define STRATA_CHANGE_SIZE 16u
#define STRATA_BRANCH_SIZE 14u
#define STRATA_TAG_SIZE    14u

static bool in_pool(const strata_repo_t *repo, const char *s) {
    if (s == NULL || repo->name_pool == NULL) return false;
    return s >= repo->name_pool &&
           (size_t)(s - repo->name_pool) < repo->name_pool_used;
}

/* 1-based offset, 0 for strings outside the pool. */
static uint32_t named_offset(const strata_repo_t *repo, const char *s) {
    if (!in_pool(repo, s)) return 0u;
    return (uint32_t)(s - repo->name_pool) + 1u;
}

static size_t extra_bytes(const strata_repo_t *repo) {
    size_t n = 0u, i;
    for (i = 0u; i < repo->rev_count; i++) {
        const strata_revision_t *r = &repo->revisions[i];
        if (!in_pool(repo, r->message) && r->message != NULL) {
            n += (size_t)r->message_length + 1u;
        }
        if (!in_pool(repo, r->author) && r->author != NULL) {
            n += (size_t)r->author_length + 1u;
        }
    }
    for (i = 0u; i < repo->change_count; i++) {
        const strata_change_t *c = &repo->changes[i];
        if (!in_pool(repo, c->name) && c->name != NULL) {
            n += (size_t)c->name_length + 1u;
        }
    }
    for (i = 0u; i < repo->branch_count; i++) {
        if (!in_pool(repo, repo->branches[i].name) &&
            repo->branches[i].name != NULL) {
            n += (size_t)repo->branches[i].name_length + 1u;
        }
    }
    for (i = 0u; i < repo->tag_count; i++) {
        if (!in_pool(repo, repo->tags[i].name) && repo->tags[i].name != NULL) {
            n += (size_t)repo->tags[i].name_length + 1u;
        }
    }
    return n;
}

static size_t fixed_size(const strata_repo_t *repo) {
    return STRATA_HEADER_SIZE + repo->rev_count * STRATA_REV_SIZE +
           repo->change_count * STRATA_CHANGE_SIZE +
           repo->branch_count * STRATA_BRANCH_SIZE +
           repo->tag_count * STRATA_TAG_SIZE;
}

static size_t total_size(const strata_repo_t *repo) {
    return fixed_size(repo) + repo->name_pool_used + extra_bytes(repo);
}

/* Writes a borrowed string into the appended area (if needed) and returns
 * its 1-based offset into the combined pool. */
static uint32_t write_string(const strata_repo_t *repo, const char *s,
                             uint16_t len, unsigned char *pool_end,
                             size_t *extra) {
    size_t i;
    size_t off = repo->name_pool_used + *extra;
    if (in_pool(repo, s)) return named_offset(repo, s);
    if (s == NULL) return 0u;
    for (i = 0u; i < (size_t)len; i++) {
        pool_end[*extra + i] = (unsigned char)s[i];
    }
    pool_end[*extra + (size_t)len] = 0u;
    *extra += (size_t)len + 1u;
    return (uint32_t)off + 1u;
}

int strata_serialize(const strata_repo_t *repo,
                     unsigned char *out, size_t capacity, size_t *out_size) {
    size_t need, p, i, extra = 0u;
    unsigned char *pool_end;
    static const char magic[] = STRATA_PERSIST_MAGIC;
    if (repo == NULL || out_size == NULL) return STRATA_ERR_NULL;
    need = total_size(repo);
    *out_size = need;
    if (out == NULL) return STRATA_OK; /* size-only query */
    if (capacity < need) return STRATA_ERR_CAPACITY;
    for (p = 0u; p < 8u; p++) {
        out[p] = (unsigned char)magic[p];
    }
    p = 8u;
    put_u32(out + p, (uint32_t)repo->rev_count); p += 4u;
    put_u32(out + p, (uint32_t)repo->change_count); p += 4u;
    put_u32(out + p, (uint32_t)repo->branch_count); p += 4u;
    put_u32(out + p, (uint32_t)repo->tag_count); p += 4u;
    put_u32(out + p, (uint32_t)repo->name_pool_used); p += 4u;
    put_u32(out + p, (repo->current_branch == STRATA_NO_BRANCH)
                         ? 0xFFFFFFFFu : (uint32_t)repo->current_branch);
    p += 4u;
    put_u64(out + p, (uint64_t)repo->current_rev); p += 8u;
    out[p++] = repo->has_baseline ? 1u : 0u;

    for (i = 0u; i < repo->rev_count; i++) {
        const strata_revision_t *r = &repo->revisions[i];
        put_u64(out + p, (uint64_t)r->id); p += 8u;
        put_u64(out + p, (uint64_t)r->parents[0]); p += 8u;
        put_u64(out + p, (uint64_t)r->parents[1]); p += 8u;
        out[p++] = r->parent_count;
        put_u32(out + p, (uint32_t)r->version); p += 4u;
        put_u64(out + p, (uint64_t)r->timestamp); p += 8u;
        put_u32(out + p, 0u); p += 4u; /* patched below */
        put_u16(out + p, r->message_length); p += 2u;
        put_u32(out + p, 0u); p += 4u; /* patched below */
        put_u16(out + p, r->author_length); p += 2u;
        put_u32(out + p, (uint32_t)r->change_offset); p += 4u;
        put_u32(out + p, (uint32_t)r->change_count); p += 4u;
    }
    for (i = 0u; i < repo->change_count; i++) {
        const strata_change_t *c = &repo->changes[i];
        out[p++] = (unsigned char)c->action;
        out[p++] = (unsigned char)c->reason;
        put_u32(out + p, (uint32_t)c->source_cp); p += 4u;
        put_u32(out + p, (uint32_t)c->target_cp); p += 4u;
        put_u32(out + p, 0u); p += 4u; /* patched below */
        put_u16(out + p, c->name_length); p += 2u;
    }
    for (i = 0u; i < repo->branch_count; i++) {
        put_u32(out + p, 0u); p += 4u; /* patched below */
        put_u16(out + p, repo->branches[i].name_length); p += 2u;
        put_u64(out + p, (uint64_t)repo->branches[i].head); p += 8u;
    }
    for (i = 0u; i < repo->tag_count; i++) {
        put_u32(out + p, 0u); p += 4u; /* patched below */
        put_u16(out + p, repo->tags[i].name_length); p += 2u;
        put_u64(out + p, (uint64_t)repo->tags[i].rev); p += 8u;
    }
    for (i = 0u; i < repo->name_pool_used; i++) {
        out[p + i] = (unsigned char)repo->name_pool[i];
    }
    pool_end = out + fixed_size(repo) + repo->name_pool_used;

    /* Patch string offsets once the appended area is positioned. */
    p = STRATA_HEADER_SIZE;
    for (i = 0u; i < repo->rev_count; i++) {
        const strata_revision_t *r = &repo->revisions[i];
        p += 8u + 8u + 8u + 1u + 4u + 8u;
        put_u32(out + p, write_string(repo, r->message, r->message_length,
                                      pool_end, &extra)); p += 4u;
        p += 2u;
        put_u32(out + p, write_string(repo, r->author, r->author_length,
                                      pool_end, &extra)); p += 4u;
        p += 2u + 4u + 4u;
    }
    p = STRATA_HEADER_SIZE + repo->rev_count * STRATA_REV_SIZE;
    for (i = 0u; i < repo->change_count; i++) {
        const strata_change_t *c = &repo->changes[i];
        p += 2u + 4u + 4u;
        put_u32(out + p, write_string(repo, c->name, c->name_length,
                                      pool_end, &extra)); p += 4u;
        p += 2u;
    }
    p = STRATA_HEADER_SIZE + repo->rev_count * STRATA_REV_SIZE +
        repo->change_count * STRATA_CHANGE_SIZE;
    for (i = 0u; i < repo->branch_count; i++) {
        put_u32(out + p, write_string(repo, repo->branches[i].name,
                                      repo->branches[i].name_length,
                                      pool_end, &extra)); p += 4u;
        p += 2u + 8u;
    }
    for (i = 0u; i < repo->tag_count; i++) {
        put_u32(out + p, write_string(repo, repo->tags[i].name,
                                      repo->tags[i].name_length,
                                      pool_end, &extra)); p += 4u;
        p += 2u + 8u;
    }
    return STRATA_OK;
}

/* Validates one stored string offset and advances the combined pool cursor.
 * Returns false when the offset/length cannot fit. */
static bool check_string(const unsigned char *data, size_t fixed,
                         size_t base_pool, size_t pool_capacity,
                         size_t *pool_used, uint32_t off, uint16_t len) {
    size_t idx;
    (void)data;
    (void)fixed;
    if (off == 0u) return true;
    idx = (size_t)off - 1u;
    if (idx < base_pool) {
        return idx + (size_t)len <= base_pool;
    }
    if (idx != *pool_used) return false;
    if ((size_t)len + 1u > pool_capacity - *pool_used) return false;
    *pool_used += (size_t)len + 1u;
    return true;
}

/* Copies a validated string into the restored pool and returns its pointer.
 * Appended strings are contiguous after the original pool bytes. */
static const char *restore_string(strata_repo_t *repo,
                                  const unsigned char *pool_data,
                                  size_t base_pool, uint32_t off,
                                  uint16_t len) {
    size_t idx, i;
    if (off == 0u) return NULL;
    idx = (size_t)off - 1u;
    if (idx < base_pool) return &repo->name_pool[idx];
    for (i = 0u; i < (size_t)len; i++) {
        repo->name_pool[idx + i] = (char)pool_data[idx + i];
    }
    repo->name_pool[idx + (size_t)len] = '\0';
    repo->name_pool_used = idx + (size_t)len + 1u;
    return &repo->name_pool[idx];
}

int strata_deserialize(const unsigned char *data, size_t size,
                       strata_repo_t *repo) {
    size_t p, i, fixed, base_pool, pool_used;
    static const char magic[] = STRATA_PERSIST_MAGIC;
    uint32_t rev_n, chg_n, br_n, tag_n, cb;
    uint64_t cur_rev;
    uint8_t has_base;
    const unsigned char *pool_data;
    if (data == NULL || repo == NULL) return STRATA_ERR_NULL;
    if (size < STRATA_HEADER_SIZE) return STRATA_ERR_INVALID_ARG;
    for (p = 0u; p < 8u; p++) {
        if (data[p] != (unsigned char)magic[p]) return STRATA_ERR_INVALID_ARG;
    }
    p = 8u;
    rev_n = get_u32(data + p); p += 4u;
    chg_n = get_u32(data + p); p += 4u;
    br_n = get_u32(data + p); p += 4u;
    tag_n = get_u32(data + p); p += 4u;
    base_pool = (size_t)get_u32(data + p); p += 4u;
    cb = get_u32(data + p); p += 4u;
    cur_rev = get_u64(data + p); p += 8u;
    has_base = data[p++];

    if (rev_n > repo->rev_capacity || chg_n > repo->change_capacity ||
        br_n > repo->branch_capacity || tag_n > repo->tag_capacity ||
        base_pool > repo->name_pool_capacity) {
        return STRATA_ERR_CAPACITY;
    }
    if (cb != 0xFFFFFFFFu && cb >= br_n) return STRATA_ERR_INVALID_ARG;
    fixed = STRATA_HEADER_SIZE + (size_t)rev_n * STRATA_REV_SIZE +
            (size_t)chg_n * STRATA_CHANGE_SIZE +
            (size_t)br_n * STRATA_BRANCH_SIZE +
            (size_t)tag_n * STRATA_TAG_SIZE;
    if (size < fixed || size - fixed < base_pool) {
        return STRATA_ERR_INVALID_ARG;
    }
    pool_data = data + fixed;

    /* Pass 1: validate structure and every string offset. Nothing is
     * written here, so any failure leaves the repository untouched. */
    pool_used = base_pool;
    p = STRATA_HEADER_SIZE;
    for (i = 0u; i < rev_n; i++) {
        uint8_t parent_count = data[p + 8u + 8u + 8u];
        uint32_t msg_off, auth_off, chg_off, chg_count;
        uint16_t msg_len, auth_len;
        size_t q = p;
        q += 8u + 8u + 8u + 1u + 4u + 8u;
        msg_off = get_u32(data + q); q += 4u;
        msg_len = get_u16(data + q); q += 2u;
        auth_off = get_u32(data + q); q += 4u;
        auth_len = get_u16(data + q); q += 2u;
        chg_off = get_u32(data + q); q += 4u;
        chg_count = get_u32(data + q);
        if (parent_count > 2u) return STRATA_ERR_INVALID_ARG;
        if ((size_t)chg_off > chg_n ||
            (size_t)chg_count > chg_n - (size_t)chg_off) {
            return STRATA_ERR_INVALID_ARG;
        }
        if (!check_string(data, fixed, base_pool, repo->name_pool_capacity,
                          &pool_used, msg_off, msg_len) ||
            !check_string(data, fixed, base_pool, repo->name_pool_capacity,
                          &pool_used, auth_off, auth_len)) {
            return STRATA_ERR_INVALID_ARG;
        }
        p = q + 4u;
    }
    for (i = 0u; i < chg_n; i++) {
        size_t q = p + 2u + 4u + 4u;
        uint32_t off = get_u32(data + q);
        uint16_t len = get_u16(data + q + 4u);
        if (!check_string(data, fixed, base_pool, repo->name_pool_capacity,
                          &pool_used, off, len)) {
            return STRATA_ERR_INVALID_ARG;
        }
        p += STRATA_CHANGE_SIZE;
    }
    for (i = 0u; i < br_n; i++) {
        uint32_t off = get_u32(data + p);
        uint16_t len = get_u16(data + p + 4u);
        if (!check_string(data, fixed, base_pool, repo->name_pool_capacity,
                          &pool_used, off, len)) {
            return STRATA_ERR_INVALID_ARG;
        }
        p += STRATA_BRANCH_SIZE;
    }
    for (i = 0u; i < tag_n; i++) {
        uint32_t off = get_u32(data + p);
        uint16_t len = get_u16(data + p + 4u);
        if (!check_string(data, fixed, base_pool, repo->name_pool_capacity,
                          &pool_used, off, len)) {
            return STRATA_ERR_INVALID_ARG;
        }
        p += STRATA_TAG_SIZE;
    }
    if (size - fixed < pool_used) return STRATA_ERR_INVALID_ARG;
    if (pool_used > 0u && repo->name_pool == NULL) return STRATA_ERR_NULL;

    /* Pass 2: commit the snapshot. */
    for (i = 0u; i < base_pool; i++) {
        repo->name_pool[i] = (char)pool_data[i];
    }
    repo->name_pool_used = base_pool;
    repo->rev_count = rev_n;
    repo->change_count = chg_n;
    repo->branch_count = br_n;
    repo->tag_count = tag_n;
    repo->current_rev = (strata_rev_id_t)cur_rev;
    repo->current_branch = (cb == 0xFFFFFFFFu)
                               ? STRATA_NO_BRANCH : (size_t)cb;
    repo->has_baseline = has_base != 0u;

    p = STRATA_HEADER_SIZE;
    for (i = 0u; i < rev_n; i++) {
        strata_revision_t *r = &repo->revisions[i];
        uint32_t msg_off, auth_off;
        r->id = (strata_rev_id_t)get_u64(data + p); p += 8u;
        r->parents[0] = (strata_rev_id_t)get_u64(data + p); p += 8u;
        r->parents[1] = (strata_rev_id_t)get_u64(data + p); p += 8u;
        r->parent_count = data[p++];
        r->version = (sucs_version_t)get_u32(data + p); p += 4u;
        r->timestamp = (strata_time_t)get_u64(data + p); p += 8u;
        msg_off = get_u32(data + p); p += 4u;
        r->message_length = get_u16(data + p); p += 2u;
        auth_off = get_u32(data + p); p += 4u;
        r->author_length = get_u16(data + p); p += 2u;
        r->change_offset = (size_t)get_u32(data + p); p += 4u;
        r->change_count = (size_t)get_u32(data + p); p += 4u;
        r->message = restore_string(repo, pool_data, base_pool, msg_off,
                                    r->message_length);
        r->author = restore_string(repo, pool_data, base_pool, auth_off,
                                   r->author_length);
    }
    for (i = 0u; i < chg_n; i++) {
        strata_change_t *c = &repo->changes[i];
        uint32_t name_off;
        c->action = (sucs_suvmp_action_t)data[p++];
        c->reason = (sucs_suvmp_reason_t)data[p++];
        c->source_cp = (sucs_char_t)get_u32(data + p); p += 4u;
        c->target_cp = (sucs_char_t)get_u32(data + p); p += 4u;
        name_off = get_u32(data + p); p += 4u;
        c->name_length = get_u16(data + p); p += 2u;
        c->name = restore_string(repo, pool_data, base_pool, name_off,
                                 c->name_length);
    }
    for (i = 0u; i < br_n; i++) {
        uint32_t name_off = get_u32(data + p); p += 4u;
        repo->branches[i].name_length = get_u16(data + p); p += 2u;
        repo->branches[i].head = (strata_rev_id_t)get_u64(data + p); p += 8u;
        repo->branches[i].name = restore_string(repo, pool_data, base_pool,
                                                name_off,
                                                repo->branches[i].name_length);
    }
    for (i = 0u; i < tag_n; i++) {
        uint32_t name_off = get_u32(data + p); p += 4u;
        repo->tags[i].name_length = get_u16(data + p); p += 2u;
        repo->tags[i].rev = (strata_rev_id_t)get_u64(data + p); p += 8u;
        repo->tags[i].name = restore_string(repo, pool_data, base_pool,
                                            name_off,
                                            repo->tags[i].name_length);
    }
    return STRATA_OK;
}
