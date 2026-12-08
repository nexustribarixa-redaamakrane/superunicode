#ifndef STRATA_STRATA_PERSIST_H
#define STRATA_STRATA_PERSIST_H

/* STRATA persistence: deterministic, endian-neutral binary snapshots of a
 * repository into caller-owned buffers. The library itself never performs
 * file I/O; hosts read/write the produced bytes however they wish (the
 * strata_inspector tool uses stdio for that).
 *
 * Format (all integers little-endian, no padding):
 *   magic "STRATA1\0" (8 bytes)
 *   header: u32 rev_count, u32 change_count, u32 branch_count, u32 tag_count,
 *           u32 name_pool_used, u32 current_branch (0xFFFFFFFF = detached),
 *           u64 current_rev, u8 has_baseline
 *   revisions: u64 id, u64 parent0, u64 parent1, u8 parent_count, u32 version,
 *              u64 timestamp, u32 msg_off, u16 msg_len, u32 author_off,
 *              u16 author_len, u32 change_offset, u32 change_count
 *   changes:   u8 action, u8 reason, u32 source_cp, u32 target_cp,
 *              u32 name_off, u16 name_length
 *   branches:  u32 name_off, u16 name_length, u64 head
 *   tags:      u32 name_off, u16 name_length, u64 rev
 *   name pool bytes (NUL-terminated slices referenced by the offsets)
 *
 * Offsets are relative to the name-pool section, so deserialization can
 * rebase borrowed pointers into the caller's name_pool buffer. IDs are
 * non-cryptographic content hashes, as documented in strata.h.
 */

#include <stddef.h>
#include <stdint.h>

#include "strata/strata.h"

#ifdef __cplusplus
extern "C" {
#endif

#define STRATA_PERSIST_MAGIC "STRATA1"

/* Writes a snapshot into `out` (may be NULL to size the buffer). Returns
 * STRATA_OK and sets *out_size, or STRATA_ERR_CAPACITY with *out_size set
 * to the required size. */
int strata_serialize(const strata_repo_t *repo,
                     unsigned char *out, size_t capacity, size_t *out_size);

/* Restores a snapshot into a repository initialized with
 * strata_repo_init(). All caller capacities must fit the stored counts;
 * otherwise STRATA_ERR_CAPACITY. Malformed/truncated input returns
 * STRATA_ERR_INVALID_ARG. On failure the repository is left unchanged. */
int strata_deserialize(const unsigned char *data, size_t size,
                       strata_repo_t *repo);

#ifdef __cplusplus
}
#endif

#endif /* STRATA_STRATA_PERSIST_H */
