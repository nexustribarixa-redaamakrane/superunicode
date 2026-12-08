# STRATA (SUAS-023) - Character Version Control section
#
# Versioning the repertoire itself: revisions, branches, tags, diffs and
# merges over SUVMP character changes. The specification lives in
# docs/suas/SUAS-023-strata.md; this page is the public overview.

$Pages['ucd/strata'] = @{
    path      = 'ucd/strata.html'
    sec       = 'ucd'
    title     = 'STRATA - Character Version Control'
    desc      = 'SUAS-023: Git-like revisions, branches, tags, diffs and merges over the SuperUnicode character repertoire.'
    crumbName = 'STRATA'
    crumbs    = @( @{ label = 'Machine-Instruction Database'; href = 'index.html' } )
    h1        = 'STRATA - <span class="grad">Character Version Control</span>'
    subtitle  = 'Version the repertoire itself, not the files that describe it.'
    body      = @(
        @{ t = 'p'; html = '<strong>STRATA</strong> (SUAS-023) is to the SuperUnicode character repertoire what Git is to source code. A revision is a committed set of character-level changes &mdash; allocations, renames, relocations, deletions and merges &mdash; not a snapshot of a data file. Any codepoint can be queried at any historical revision, and every answer is computed from that revision&rsquo;s ancestry.' }
        @{ t = 'h2'; html = 'What a repository holds' }
        @{ t = 'table'; head = @('Concept', 'Meaning'); rows = @(
                @('<span class="mono">revision</span>', 'An immutable commit: deterministic 64-bit id, 0/1/2 parents, SuperUnicode version, logical timestamp, borrowed message/author, and its changes.')
                @('<span class="mono">change</span>', 'One SUVMP action (ALLOCATE / RENAME / RELOCATE / DELETE / MERGE) with its reason, source, target and optional name.')
                @('<span class="mono">branch</span>', 'A named head revision. <span class="mono">main</span> starts at the 0.1.0 baseline; branches can diverge and merge.')
                @('<span class="mono">tag</span>', 'A named revision pointer, conventionally a release such as <span class="mono">0.1.0</span>.')
                @('<span class="mono">staging</span>', 'Caller-owned pending changes; a commit validates all of them against its parent before publishing.')
            ) 
        }
        @{ t = 'h2'; html = 'Separate from SUVMP' }
        @{ t = 'p'; html = 'The responsibilities are deliberately split. <span class="mono">SUVMP</span> is the authoritative mutation and state resolver: it defines what an allocate, rename, relocate, delete or merge means, scoped by version, and resolves one codepoint at one version. <span class="mono">STRATA</span> manages history around those mutations.' }
        @{ t = 'ul'; items = @(
                'STRATA stores changes, never a second copy of the repertoire. Historical state is reconstructed by replaying a revision&rsquo;s ancestry through SUVMP on top of the UCD baseline.'
                'A merge revision stores <em>only</em> explicit conflict resolutions &mdash; it never duplicates a parent&rsquo;s changes. Both parents&rsquo; ancestry already supplies the merged state.'
                'Ambiguous criss-cross merge bases are rejected with <span class="mono">STRATA_ERR_AMBIGUOUS_BASE</span> instead of picking an arbitrary ancestor.'
            )
        }
        @{ t = 'h2'; html = 'Caller-owned, freestanding' }
        @{ t = 'p'; html = 'The library performs zero dynamic allocation and no file I/O. Repository storage (revisions, change pool, name pool, staging, branches, tags) is caller-provided. Ancestry-dependent operations have <span class="mono">_ex</span> variants taking a <span class="mono">strata_scratch_t</span> (a temporary SUVMP rule array plus a DFS/visited walk buffer); the legacy forms use a fixed internal stack bounded by <span class="mono">STRATA_TRAVERSAL_LIMIT</span>. Insufficient scratch returns <span class="mono">STRATA_ERR_CAPACITY</span> before any state changes.' }
        @{ t = 'h2'; html = 'Persistence and inspection' }
        @{ t = 'p'; html = '<span class="mono">strata_serialize</span> / <span class="mono">strata_deserialize</span> (<span class="mono">strata_persist.h</span>) turn a repository into a deterministic, endian-neutral snapshot in a caller buffer. Serialization uses explicit little-endian packing, appends borrowed messages/authors/names into the snapshot name-pool section, and uses 1-based string offsets so offset 0 is unambiguously NULL. Deserialization validates the complete snapshot before mutating, so truncated or malformed input leaves the target unchanged. The host decides whether the bytes become a file, a page or an IPC payload.' }
        @{ t = 'spec'; html = 'strata_inspector &lt;snapshot.strata&gt; info<br>strata_inspector &lt;snapshot.strata&gt; log<br>strata_inspector &lt;snapshot.strata&gt; show [ref]<br>strata_inspector &lt;snapshot.strata&gt; diff &lt;from&gt; [to]<br>strata_inspector &lt;snapshot.strata&gt; status<br>strata_inspector &lt;snapshot.strata&gt; branches<br>strata_inspector &lt;snapshot.strata&gt; tags<br><br>ref = HEAD | branch | tag | 64-bit hex id | unambiguous hex prefix' }
        @{ t = 'note'; html = '<span class="mono">tools/strata_inspector.c</span> is the reference reader. It loads a snapshot into fixed caller buffers (no malloc) and exposes the commands above; <span class="mono">--write-demo</span> writes a sample repository and <span class="mono">--selftest</span> exercises the round-trip and every command.' }
        @{ t = 'h2'; html = 'API at a glance' }
        @{ t = 'table'; head = @('Area', 'Entry points'); rows = @(
                @('Repository', '<span class="mono">strata_repo_init</span>, <span class="mono">strata_create_baseline</span>')
                @('Staging / commit', '<span class="mono">strata_stage</span>, <span class="mono">strata_status</span>, <span class="mono">strata_commit</span>, <span class="mono">strata_commit_ex</span>')
                @('History', '<span class="mono">strata_log(_ex)</span>, <span class="mono">strata_is_ancestor(_ex)</span>, <span class="mono">strata_is_ancestor_checked_ex</span>, <span class="mono">strata_get_history</span>')
                @('Historical state', '<span class="mono">strata_resolve_at(_ex)</span>, <span class="mono">strata_name_at(_ex)</span>, <span class="mono">strata_is_allocated_at(_ex)</span>, <span class="mono">strata_resolve_at_version(_ex)</span>')
                @('Branches / tags', '<span class="mono">strata_branch_create</span>, <span class="mono">strata_branch_head</span>, <span class="mono">strata_tag_create/get/delete</span>, <span class="mono">strata_checkout(_branch)</span>')
                @('Diff / merge', '<span class="mono">strata_diff(_ex)</span>, <span class="mono">strata_merge(_ex)</span>, <span class="mono">strata_commit_merge(_ex)</span>')
                @('Reset / revert', '<span class="mono">strata_reset</span>, <span class="mono">strata_revert(_ex)</span>')
                @('Persistence', '<span class="mono">strata_serialize</span>, <span class="mono">strata_deserialize</span>')
            ) 
        }
        @{ t = 'h2'; html = 'Specification and tests' }
        @{ t = 'ul'; items = @(
                '<a href="https://github.com/NexusTribarixa-RedaAmakrane/superunicode/blob/main/docs/suas/SUAS-023-strata.md">SUAS-023 - STRATA</a> (full specification, conformance requirements and API contracts)'
                '<a href="naming.html">Naming and SUVMP rectifications</a> &mdash; the mutation policy STRATA versions'
                '<span class="mono">tests/test_strata.c</span>, <span class="mono">tests/test_strata_suvmp.c</span>, <span class="mono">tests/test_strata_persist.c</span> and the <span class="mono">strata_inspector --selftest</span> CTest case'
            )
        }
        @{ t = 'callout'; html = 'Status: all 68 project tests pass, including STRATA regression, SUVMP/STRATA cross-system parity, persistence round-trips/malformed input, and the inspector CLI. The library builds as strict C99 (<span class="mono">-std=c99 -Wall -Wextra -Wpedantic -ffreestanding</span>) with no heap and no I/O.' }
    )
}
