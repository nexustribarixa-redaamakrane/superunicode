# SUAS-023 - STRATA (SuperUnicode Character Version Control System)

**Standard ID:** SUAS-023
**Status:** 0.1.0 - Published
**Scope:** Git-like version control over the SuperUnicode character repertoire: revisions, branches, tags, checkout, log, diff, merge, status, reset and revert
**Applies To:** SUVMP, SUCD, the generated UCD name database, the OpenWindows kernel character database
**Last Updated:** 2026-12-08

## 1. Overview

STRATA is to the SuperUnicode character repertoire what Git is to source
code. It gives every character a version-controlled history and every
repertoire state a traceable revision.

STRATA is **not** Git, not a Git wrapper, and not a file-oriented VCS
applied to data files. Its commits contain character-level changes —
allocations, renames, relocations, deletions and merges — validated
against SUVMP rules and resolved through the SUVMP/UCD machinery.

The implementation lives in `include/strata/strata.h` and
`src/strata/strata.c` (library `strata_static`), freestanding C99 with
zero dynamic allocation.

## 2. STRATA vs SUVMP

The responsibilities are deliberately separated:

| System | Responsibility |
|---|---|
| **SUVMP** | Defines and records character-level mutations (allocate / rename / relocate / delete / merge) with reasons, scoped by SuperUnicode version. Resolves one codepoint's name/state at a version. |
| **STRATA** | Manages history around those mutations: revisions (commits), branches, tags, checkout, log, diff, branch merging with conflict detection, reset, revert. |

STRATA stores changes; it does not store a second copy of the
repertoire. The character state at any revision is computed by replaying
that revision's ancestry changes through SUVMP on top of the UCD
baseline. Historical queries therefore always answer for the requested
revision — never silently from the latest database.

## 3. Repository model

A repository (`strata_repo_t`) is caller-backed fixed-capacity storage,
in the house style of the SUVMP registry:

- a revision array (`strata_revision_t`),
- a change pool (`strata_change_t`) holding every committed change,
- a name pool holding copied, NUL-terminated change names,
- a staging area for pending changes,
- branch and tag tables.

There is no heap allocation and no file I/O in the library: persistence
(as files, pages or IPC) is the host's concern, exactly as with the
other freestanding libraries. `strata_persist.h` supplies deterministic
snapshot serialization/deserialization into caller-owned byte buffers;
the host decides whether those bytes become a file, a page or an IPC
payload. Revision messages/authors are borrowed slices; change names are
copied into the name pool at stage time.

## 4. Revision model

Each revision (`strata_revision_t`) contains:

- `id` — a 64-bit deterministic content hash (FNV-1a over a domain
  separator, parents, version, timestamp, message/author presence markers
  and lengths, and every change). Identical content on the same parent
  yields the same id on any platform. The hash is NOT cryptographic or
  collision-resistant; a duplicate id already in the repository is
  rejected rather than published twice. `0` is reserved for "no revision".
- `parents[2]` + `parent_count` — 0 for the baseline, 1 for a normal
  commit/revert, 2 for a merge commit. The parent graph is a DAG;
  parents always predate their children, so it is acyclic by
  construction.
- `version` — the SuperUnicode version the revision takes effect at
  (its changes become SUVMP rules effective at this version).
- `timestamp` — a caller-supplied logical clock (freestanding code has
  no clock; hosts may use a counter, build number or wall time).
- `message` / `author` — borrowed slices with explicit lengths.
- `change_offset` / `change_count` — the revision's changes in the pool.

Revisions are **immutable once committed**: no API mutates a committed
revision. 0.1.0 is the first legitimate SuperUnicode version; 0.0.0 is
never a fallback, initial state, or revert source. Rule precedence is
SUVMP's: rules are ordered by effective version, then insertion, with
the later-added rule winning equal-version ties. `strata_reset` moves a branch pointer; it never rewrites
history. Identical recommits (same parent, content and metadata) are
rejected as duplicates rather than silently doubled.

Version invariants: an ordinary commit or revert must not have a version
older than its parent; a merge (including a fast-forward) must not be
older than either parent. Mutations sharing a version are ordered by
creation, so a merge resolution at the merge version takes precedence
over both parents' same-version operations.

### 4.1 The baseline

The first SuperUnicode release, **0.1.0**, is the baseline revision
(`strata_create_baseline`): no parents, no changes of its own — its
repertoire is the UCD bridge database as rectified by SUVMP 0.1.0.
STRATA does not invent pre-0.1.0 SuperUnicode history:
`strata_resolve_at_version` for versions before the baseline's
ancestry reports `STRATA_ERR_NOT_FOUND`.

## 5. Character changes

A change (`strata_change_t`) is one SUVMP mutation inside a revision:

| Action | Meaning | Requires (validated at commit) |
|---|---|---|
| `ALLOCATE` | Introduce a character at a free codepoint | target unallocated, name given |
| `RENAME` | Change a character's official name | source allocated, name given |
| `RELOCATE` | Move a character to a free codepoint | source allocated, target free |
| `DELETE` | Remove a character from the active repertoire | source allocated |
| `MERGE` | Absorb a duplicate into an existing character | source and target allocated |

Validation runs sequentially against the parent revision (via a
temporary SUVMP registry over the ancestry plus already-validated
staged changes), so a commit either validates as a whole or not at all;
failures leave the staged changes intact for correction.

Name changes do not by themselves change encoding slots, glyphs,
properties or meanings — those are separate versioned concerns, and a
RENAME rule never implies them (see SUAS-024-adjacent SUVMP policy in
`sucs_mutability.h`).

## 6. Historical queries

- `strata_resolve_at(repo, rev, cp, scratch, …)` — full SUVMP
  resolution (state, name slice, redirect, origin) as of a revision.
- `strata_name_at` / `strata_is_allocated_at` — conveniences over it.
- `strata_resolve_at_version(repo, version, cp, …)` — newest revision
  on the current branch ancestry at or below a SuperUnicode version.
- `strata_get_history(repo, cp, out, cap)` — every recorded mutation
  naming the codepoint, tagged with its revision and version, in
  creation order; returns the total so callers can size buffers.
- `strata_diff(repo, from, to, …)` — per-codepoint effective-state
  differences between two revisions.
- `strata_log(repo, from, out, cap)` — ancestry in log order; `NULL`
  output is a count-only query. `strata_log_ex` takes caller traversal
  scratch for repositories larger than `STRATA_TRAVERSAL_LIMIT`.
- `strata_is_ancestor` / `_ex` — reachability; nonexistent ids are never
  ancestral (the traversal is iterative, with a fixed limit in the
  legacy form and caller scratch in the `_ex` form).

### 6.1 Example: one codepoint, three names

```c
/* Custom registry over a STRATA repository with the U+2118 ladder:
 * 0.0.0  SCRIPT CAPITAL P                    ACTIVE
 * 0.1.0  WEIERSTRASS ELLIPTIC FUNCTION       RENAMED
 * 0.2.0  WEIERSTRASS ELLIPTIC FUNCTION SYMBOL RENAMED
 * resolve_at() at each revision reports that era's name; the older
 * revisions keep reporting theirs after newer commits land. */
```

## 7. Branches, tags, checkout, reset

- `main` is created by `strata_create_baseline` and selected.
- `strata_branch_create(name, from_rev)` opens an independent line
  (`experimental`, `legacy-rectifications`, …) without switching.
- `strata_checkout_branch` selects a branch; `strata_checkout(rev)`
  detaches at an arbitrary revision (commits then move no branch).
- `strata_tag_create/get/delete` name revisions, conventionally
  releases (`0.1.0`).
- `strata_reset(rev)` moves the current branch head (or detached
  position) to a revision. History itself is never rewritten.
- `strata_revert(rev, …)` creates a *new* revision inverting a
  revision's changes (allocate↔delete with the previous name restored,
  rename-back, relocate-back, merge inverted by re-allocating the
  source). The reverted revision remains fully queryable.

Commits made while detached advance only the checkout position.

## 8. Merging branches

`strata_merge(repo, branch, …)` integrates another branch into the
current position:

1. The **merge base** is the newest common ancestor of the two heads.
2. Changes unique to each side since the base are compared per
   codepoint. Identical changes are taken once.
3. A codepoint changed differently on both sides is a **conflict**
   (allocate/allocate, rename/rename, delete-vs-modify,
   relocate/relocate, merge/merge, or two sources claiming one target).
   Conflicts are reported as `strata_conflict_t` records and **nothing
   is committed** — conflicting character modifications are never
   silently resolved.
4. Without conflicts, a merge revision with parents
   `[current head, other head]` is created directly (or the head is
   fast-forwarded when the current head is an ancestor of the other).
5. Resolution is explicit: stage the chosen outcome for each
   conflicted codepoint, then `strata_commit_merge` creates the merge
   revision from the staged resolutions plus the other side's
   non-conflicting changes. It refuses while any conflict lacks a
   staged resolution.

## 9. Integration with SUVMP and the UCD

- STRATA changes convert 1:1 to SUVMP rules (effective version = the
  revision's version; names are pool copies, NUL-terminated as SUVMP
  expects). Historical resolution is literally
  `sucs_suvmp_resolve()` over a registry built from the ancestry.
- The baseline repertoire is the generated UCD name database
  (`sucs_ucd_names`, SUVMP-0.1.0-effective) — STRATA adds history on
  top of it; it does not fork the data.
- SUVMP remains usable standalone: its built-in registry is the
  0.1.0 policy record, and a STRATA repository seeded from it
  (baseline + the builtin rules as the first commits) is a supported
  bootstrap pattern. The built-in mutation records are canonicalized in
  `sucd/SUVMutations.txt`, which `tools/gen_suvmp.py` compiles from the
  pinned Unicode 18.0 UCD inputs; Unicode-derived rules are generated
  into `src/sucs_mutability_rules.inc`, while native `ALLOCATE` rules
  remain handwritten in `src/sucs_mutability.c`.

## 10. API summary

| Area | Entry points |
|---|---|
| Repository | `strata_repo_init`, `strata_create_baseline` |
| Staging | `strata_stage`, `strata_status` |
| Commit | `strata_commit`, `strata_commit_ex` |
| Inspection | `strata_get_revision`, `strata_revision_count`, `strata_current_rev`, `strata_log`, `strata_log_ex`, `strata_is_ancestor`, `strata_is_ancestor_ex`, `strata_is_ancestor_checked_ex` |
| Checkout | `strata_checkout`, `strata_checkout_branch`, `strata_reset`, `strata_revert`, `strata_revert_ex` |
| Branches/tags | `strata_branch_create`, `strata_branch_head`, `strata_tag_create/get/delete` |
| Historical queries | `strata_resolve_at`, `strata_resolve_at_ex`, `strata_is_allocated_at`, `strata_is_allocated_at_ex`, `strata_name_at`, `strata_name_at_ex`, `strata_resolve_at_version`, `strata_resolve_at_version_ex`, `strata_get_history`, `strata_diff`, `strata_diff_ex` |
| Merging | `strata_merge`, `strata_merge_ex`, `strata_commit_merge`, `strata_commit_merge_ex` |
| Persistence | `strata_serialize`, `strata_deserialize` (`strata_persist.h`) |

Ancestry-dependent operations exist in two forms. The legacy form takes a
fixed internal traversal stack bounded by `STRATA_TRAVERSAL_LIMIT`; the
`_ex` form takes a caller-provided `strata_scratch_t` (a temporary SUVMP
rule array plus a DFS/visited walk buffer) and is therefore unbounded by
repository size. Insufficient `_ex` scratch fails with
`STRATA_ERR_CAPACITY` before any state is modified.

### 10.1 Persistence

`strata_serialize(repo, out, capacity, &size)` writes a canonical,
endian-neutral snapshot (explicit little-endian packing, no struct
padding, no libc) and is a pure function of repository state.
`out == NULL` is a size-only query; a short buffer returns
`STRATA_ERR_CAPACITY` with the required size. Borrowed messages, authors,
branch names, tag names and change names are appended to the snapshot's
name-pool section, so a restored repository owns all of its strings.
`strata_deserialize(data, size, repo)` validates the whole snapshot
(magic, capacities, record structure, string offsets and lengths) before
mutating, so malformed/truncated input leaves the target repository
unchanged. Offsets are 1-based, keeping 0 exclusively as the NULL marker
even though a pooled name may start at pool offset 0.

`tools/strata_inspector.c` is the host-side reference reader. It loads a
snapshot into fixed caller buffers (no malloc) and exposes `info`, `log`,
`show`, `diff`, `status`, `branches` and `tags`; `--write-demo` creates a
small sample repository and `--selftest` exercises the round-trip plus
all commands as a CTest case.

All functions return `STRATA_OK` (0) or a negative `STRATA_ERR_*`;
count-returning queries (`strata_status`, `strata_get_history`,
`strata_diff`, `strata_log`) follow the house convention of returning
totals so callers can size buffers with a NULL/0 query.

## 11. Conformance Requirements

1. **[C1]** A committed revision MUST be immutable; later commits MUST
   NOT change what historical queries return for it. (Section 4)
2. **[C2]** Historical queries MUST resolve against the requested
   revision's ancestry, never silently against the latest state.
   (Section 6)
3. **[C3]** A commit MUST validate every staged change against its
   parent revision before creating the revision. (Section 5)
4. **[C4]** Branch merging MUST NOT silently resolve conflicting
   character modifications. (Section 8)
5. **[C5]** Versions before the 0.1.0 baseline MUST NOT resolve to
   invented history. (Section 4.1)
6. **[C6]** A merge revision MUST NOT duplicate its second parent's
   changes; both parents' ancestry supplies the merged state. (Section 8)
7. **[C7]** Nonexistent revision ids MUST NOT count as ancestors of each
   other or of real revisions; checked traversal reports an error rather
   than "unrelated" when its scratch is too small. (Sections 4, 11)
8. **[C8]** Historical registry reconstruction MUST report every SUVMP
   rule-registration or traversal error, MUST include each revision at
   most once, and MUST order equal-version rules by global revision
   creation order. (Sections 5, 10)
9. **[C9]** An ambiguous merge base MUST be rejected with
   `STRATA_ERR_AMBIGUOUS_BASE` instead of selecting an arbitrary ancestor.
   (Section 8)

## 12. Implementation Evidence

`include/strata/strata.h`, `include/strata/strata_persist.h`,
`src/strata/strata.c` and `src/strata/strata_persist.c` provide the
freestanding implementation (`strata_static`, linked against
`superunicode_static` for SUVMP/UCD resolution). Host tests in
`tests/test_strata.c`, `tests/test_strata_suvmp.c` and
`tests/test_strata_persist.c` cover the baseline, allocate/rename/relocate/
merge/delete, branches, clean and conflicted merges with resolution,
fast-forward and already-up-to-date merges, merge-parent DAG replay,
no duplicated right-parent changes, version ordering, sequential
rename inversion during revert, revert after later commits, diff/log
count-only queries, tags, historical immutability, invalid/nonexistent
revision ids, NULL arguments, capacity errors for every pool,
caller-scratch `_ex` traversal, persistence round-trips/determinism,
truncated and undersized snapshots, and the `strata_inspector` CLI
commands.

## 13. Testing

`test_strata`, `test_strata_suvmp`, `test_strata_persist` and the
`strata_inspector --selftest` CTest case MUST cover: baseline creation;
allocation; renaming and historical name retrieval; relocation and
historical retrieval; deletion; merges; revision parent relationships;
branch creation and independent modification; revision comparison;
branch merging; merge conflicts and their resolution; invalid revisions
and codepoints; history consistency; capacity errors; traversal-scratch
exhaustion; ambiguous merge bases; STRATA/SUVMP cross-system parity;
snapshot size queries, deterministic serialization, round-trip fidelity,
and rejection of malformed snapshots; and inspector log/show/diff/status/
branch/tag output paths.

## Terms and Conventions

- **Revision** — an immutable snapshot of repertoire changes committed
  as one unit (Git's "commit", adapted to character data).
- **Ancestry** — a revision plus everything reachable through parents.
- **Merge base** — the newest common ancestor of two heads.
- **Checkout** — selecting the revision subsequent commits build on.
- **Effective name** — the name SUVMP resolution yields at a revision.
