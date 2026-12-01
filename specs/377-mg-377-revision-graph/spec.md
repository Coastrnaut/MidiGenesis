# Feature Specification: MG-377 Revision graph

**Feature Branch**: `worktree-agent-a2bcd5c1937cd151c` (spec directory `377-mg-377-revision-graph`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-377 Revision graph: Define immutable revision nodes, parent links and branch heads with hash validation. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Acyclic graph, no destructive rewrite, branch head updates atomic. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 "Persistent history and privacy" (full graph of immutable versions, named
versions, alternatives, branch heads, undo/redo and restore as a new version; no history rewriting) and ADR R3-0001
(docs/round3/adr/0001-workspace.md): one workspace authority with a single compare-and-commit path. Builds on MG-319
(schema: revisions, revision parents, branches), MG-320 (canonical envelope and content hashes), MG-321 (verified blob
store) and MG-322 (service). ADR 0008: only the service and storage implementations write version records.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Where may a branch head move? → A: Only to a descendant of its current head (a direct child on every commit;
  a fast-forward to a further descendant is allowed for a future promote). The storage layer enforces it as well as
  the service, so a second writer path cannot move a head backwards or sideways (`ws.store.constraint`).
- Q: How is the whole graph enumerated without a new table or listing query? → A: By walking parent links from every
  branch head (heads only advance and nothing is deleted, so every version is reachable); the walk count must equal
  the highest sequence, which also proves there are no unreachable or missing versions.
- Q: Does the check repair anything or run automatically on open? → A: No. It is an explicit read-only operation
  (service `verifyGraph`, structure only by default, content verification on request) returning findings; opening a
  workspace is unchanged.
- Q: How are damaged graphs demonstrated without production write paths that could damage them? → A: The structural
  check is a pure function over plain records, so tests hand it hand-built broken record sets; content damage uses the
  existing blob-corruption test hook of the in-memory store.
- Q: What is the nearest common ancestor when several exist (criss-cross merges)? → A: The common ancestor with the
  highest sequence (unique, deterministic). Richer merge-base rules are left to MG-384/MG-385.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - My song history is a trustworthy record (Priority: P1)

A musician who has worked on a song for weeks (edits, undos, alternatives, merges) wants to know that every version
they ever saved is still there, still means exactly what it meant when it was saved, and is connected to the versions
it came from. They (or a support tool acting for them) can ask the workspace to check its whole history and get a
clear verdict: intact, or a precise list of what is wrong.

**Why this priority**: Every later version feature (named versions, branches, diff, merge, restore) reads this graph;
if the graph can silently lose or alter versions, none of them is trustworthy.

**Independent Test**: Create a workspace, commit a chain of versions on two branches including a merge, run the graph
check and confirm it reports intact with the expected node, edge and branch counts; then damage a stored version's
content and confirm the check names that version and the damaged component.

**Acceptance Scenarios**:

1. **Given** a workspace with versions on several branches, **When** the history is checked, **Then** the verdict is
   intact and reports how many versions, parent links and branch heads were checked.
2. **Given** a version whose stored content no longer matches its recorded hash, **When** the history is checked
   with content verification, **Then** the verdict names that version and the mismatching component and the workspace
   is not changed by the check.
3. **Given** any workspace, **When** the graph is read, **Then** every version reachable from a branch head has all of
   its parents present, every parent was saved before its child, and no version is its own ancestor.

---

### User Story 2 - Nothing can quietly rewrite history (Priority: P1)

A musician (or an assistant acting on a draft) can only ever add versions. A branch's latest version can only move
forward to a version built on it; it can never be pointed back at an older version or sideways at an unrelated one,
because that would orphan saved work.

**Why this priority**: "No history rewriting" is an approved Round 3 decision; undo and restore must append, never
move a head backwards.

**Independent Test**: Attempt to move a branch head to an older version and to an unrelated version through the
storage layer directly; both are refused and the head is unchanged. Attempt to store a second version under an
existing identity; refused.

**Acceptance Scenarios**:

1. **Given** branch B at version V, **When** something tries to set B's head to an ancestor of V or a version not
   descended from V, **Then** it is refused and B still points to V.
2. **Given** a stored version, **When** something tries to store another version with the same identity or an
   already-used sequence number, **Then** it is refused and the stored version is unchanged.
3. **Given** an undo or restore, **When** it completes, **Then** a new version was appended whose parent is the
   previous head; the older versions are unchanged.

---

### User Story 3 - A save either fully happens or not at all (Priority: P2)

When a save fails part-way (disk error, crash before completion), the branch head and the version graph look exactly
as before the save: no half-written version, no head pointing at a missing version.

**Why this priority**: Atomic head updates are the acceptance criterion; they protect the graph invariants above.

**Independent Test**: Make the storage fail at the final step of a commit; the head token, the number of versions and
the graph verdict are unchanged.

**Acceptance Scenarios**:

1. **Given** a branch at version V, **When** a commit fails at its final step, **Then** the head is still V, no new
   version exists and the graph check is intact.

---

### User Story 4 - Tools can navigate the graph (Priority: P3)

Later features (alternatives, diff, merge, restore) ask simple questions of the graph: the parents and children of a
version, whether one version is an ancestor of another, and the nearest common ancestor of two versions.

**Independent Test**: On a fixed fixture graph with a fork and a merge, the answers equal a hand-computed oracle.

**Acceptance Scenarios**:

1. **Given** the fixture graph, **When** asked for the nearest common ancestor of the two branch heads, **Then** the
   fork version is returned; for a version and its own ancestor, the ancestor is returned.

### Edge Cases

- A workspace with only its initial version: intact, one node, zero parent links.
- A branch whose head is missing (damaged database): reported, never repaired automatically.
- A parent link to a missing version or to a later-saved version: reported as a graph error.
- A branch's own versions that are not on its first-parent chain (an orphaned version after a manual database edit):
  reported as orphaned.
- Gaps or duplicates in sequence numbers: reported.
- Very long histories: the check reads each version once; navigation queries are bounded by the number of versions.
- Read-only workspace: checking and navigation are reads and work; nothing is written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST expose the version history as a graph of immutable nodes (one per saved version) with
  ordered parent links (first parent = the version the change was prepared on; further parents = merged versions)
  and one head per branch.
- **FR-002**: The graph MUST be acyclic: every parent of a version was saved before it (strictly smaller sequence), and
  the check MUST detect any cycle or forward link independently of that rule.
- **FR-003**: A branch head MUST only move to a descendant of its current head (normally a direct child); moving it to
  an ancestor or an unrelated version MUST be refused by the storage layer itself, not only by the service.
- **FR-004**: An existing version MUST never be overwritten: storing a version with an existing identity or a
  non-increasing sequence number MUST be refused.
- **FR-005**: A commit's new version, its parent links and the branch head change MUST become visible together or not
  at all.
- **FR-006**: A graph check MUST verify: every head exists; every parent exists and precedes its child; no cycles;
  sequence numbers are unique and contiguous from 1; exactly one root (the initial version); each branch's versions
  form its first-parent chain from the head down to its fork point (main: down to the root); every branch's fork
  point exists.
- **FR-007**: With content verification, the check MUST also recompute each version's content hash from stored
  components and compare it with the recorded version hash and component hashes, reporting each mismatch by version
  and component.
- **FR-008**: The check MUST report findings as a list of stable codes with the affected identity; it MUST never
  modify, repair or delete anything.
- **FR-009**: The graph MUST answer parents, children, ancestor test and nearest common ancestor (by highest sequence
  among common ancestors, deterministic tie-free since sequences are unique).
- **FR-010**: Existing behaviour (commit, restore, branch creation, history listing, undo/redo through the document
  bridge) MUST be unchanged for valid use.

### Non-functional Requirements

- **NFR-001**: The graph model is part of the Qt-free, network-free core; it reads through the storage port only.
- **NFR-002**: Reads use one consistent snapshot, so a concurrent commit never produces a half-updated view.
- **NFR-003**: The check reads each version and each content blob at most once.

### Non-goals

- Garbage collection, pruning, history squashing or repair tools.
- Diff and merge semantics (MG-383..MG-385), named versions (MG-380), branch switching (MG-382).
- Any new database table or migration (the MG-319 schema already holds the graph).
- Any new studio UI: no widget, shortcut or focus change, so keyboard and accessibility behaviour are unchanged
  (history views come with later version features). No network access of any kind.

### Error states

- `ws.graph.*` findings (missing head, missing parent, forward parent, cycle, sequence gap/duplicate, multiple roots,
  orphan, fork point missing, content mismatch) in the check report.
- `ws.store.constraint` when a storage write would rewrite history (head moved backwards or sideways, duplicate
  identity or sequence).
- `ws.service.revision` for navigation on an unknown version.

### Data ownership

The workspace database owns the graph; the workspace service is the only writer (ADR 0008). The graph model is a
read-only view built from one snapshot.

### Key Entities

- **Revision node**: identity, sequence, branch it was committed on, content hash, component hashes, author, reason,
  scope, time, ordered parents.
- **Branch head**: branch identity, name, kind, head version, fork point.
- **Graph report**: counts (nodes, parent links, branches) and findings (code, subject, detail).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On every fixture workspace produced by the existing commit paths (edits, undo, redo, restore, merge,
  branches), the graph check reports zero findings.
- **SC-002**: 100% of the deliberately damaged fixtures (each invariant of FR-006/FR-007 violated once) are detected
  with the expected finding code.
- **SC-003**: 100% of attempted backwards or sideways head moves and duplicate version writes are refused, with the
  head unchanged afterwards.
- **SC-004**: A failed final commit step leaves the head and version count unchanged in 100% of trials.
- **SC-005**: Common-ancestor and ancestor answers match a hand-computed oracle on the fixture graph in 100% of cases.

## Assumptions

- Versions are never deleted (schema uses ON DELETE RESTRICT); every version is reachable from some branch head
  because heads only advance and branches are never removed (archived branches keep their head).
- The SQLite adapter and the in-memory reference store both implement the head-advance rule. Damaged-graph fixtures are built as plain
  record sets handed to the check directly (structure) or with the existing blob-corruption test hook (content), never
  through production write paths.
- Branch creation (existing) records the fork point as the branch's first head.
