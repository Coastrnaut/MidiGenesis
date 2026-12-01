# Feature Specification: MG-387 History search

**Feature Branch**: `worktree-agent-aff07b9121ee7c764` (spec directory `387-mg-387-history-search`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-387 History search: Filter by agent, provider, time, instrument, section and decision. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Indexed query tests and stable ordering. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 (full graph of immutable revisions, named versions, alternatives, branch
heads; save role decisions and minimal provenance; no history rewriting) and section 6 (source provider and model shown
per change). Builds on MG-377 (revision graph), MG-378 (revision metadata: author type, role, provider profile and
model, operation, time), MG-380 (named versions), MG-383 (version diff by stable identity) and MG-386 (restore,
history entries in the studio).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: What does a version "touch" for the instrument and section filters? → A: The change compared with its first parent
  (MG-383 identity diff): tracks with added, removed, moved or modified notes or changed track settings; sections whose
  bar range (in the older or newer version) contains a changed note's start, a changed chord's start, or whose own
  settings changed. The initial version is compared with an empty song.
- Q: Is the index saved in the workspace? → A: No. It is an in-memory read model built from one consistent snapshot and
  extended incrementally (versions are immutable, so entries never change); no schema migration.
- Q: How is "indexed" demonstrated? → A: The query reads lookup lists per filter value and intersects them, starting
  from the shortest; tests compare every query with an independent full scan over the same entries (content and
  order), count entries examined (never more than the shortest lookup list for a narrowing filter), and compare
  incremental extension with a full rebuild and with a reopened saved workspace.
- Q: Which order is "stable"? → A: Version sequence descending (unique per workspace, never reused); paging uses a
  cursor = last sequence shown, returning strictly older versions.
- Q: Default branch scope? → A: All branches (versions on archived branches included); an optional branch filter
  restricts to versions recorded on that branch.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Find the versions an agent or provider produced (Priority: P1)

A musician who let several assistant roles work on the song wants to see only the versions that, for example, the
bass role produced, or only those made through the local model, to review or restore them.

**Why this priority**: Agent and provider attribution is the main reason a history grows beyond what a person can scan.

**Independent Test**: Build a history with versions from the person, two agent roles and two provider profiles; each
filter returns exactly the versions whose recorded attribution matches, newest first.

**Acceptance Scenarios**:

1. **Given** versions by the person and by agent roles `bass` and `harmony`, **When** the person filters by agent role
   `bass`, **Then** exactly the `bass` versions are listed, newest first.
2. **Given** agent versions through provider profiles A and B, **When** filtering by profile A (or by a model label),
   **Then** only versions recorded with that provider are listed; versions without a recorded provider never match.
3. **Given** a filter "any agent", **Then** every agent-authored version is listed and no person or system version.

---

### User Story 2 - Find versions by time, instrument and section (Priority: P1)

The musician remembers "the change to the strings in the chorus yesterday afternoon" and narrows the history by a time
window, an instrument (track name, track or General MIDI program) and a section (label or start bar).

**Independent Test**: Planted versions that change only specific tracks and sections; the instrument and section
filters return exactly the versions whose change (compared with the version they were prepared on) touched that track
or that section; the time window is inclusive at both ends.

**Acceptance Scenarios**:

1. **Given** a version that changed notes of the track "Strings" only, **When** filtering by instrument "strings",
   **Then** it is listed and versions that changed only other tracks are not.
2. **Given** sections intro (bars 0-7) and chorus (bars 8-15), **When** filtering by section "chorus", **Then** versions
   whose changed notes, chords or section settings lie in bars 8-15 are listed.
3. **Given** a time window, **Then** versions created exactly at the window's start or end are included.

---

### User Story 3 - Find versions by decision (Priority: P2)

The musician wants the versions that came from an approval, a merge, a restore or a promotion, or the versions on which
a proposal was rejected.

**Acceptance Scenarios**:

1. **Given** approved, merged and restored versions, **When** filtering by decision "merge", **Then** only merge
   results are listed.
2. **Given** a rejected proposal prepared on version V, **When** filtering by decision "reject", **Then** V is listed.

---

### User Story 4 - Stable, fast results that survive a restart (Priority: P1)

Results always appear in the same order (newest version first, by the workspace's version sequence) for the same
query, after more versions were added, and after the workspace is closed and reopened; combined filters narrow the
result (all filters must match).

**Independent Test**: Seeded histories with random queries: the indexed search equals a straightforward scan of every
version for every query, in the same order; adding versions updates the index incrementally to the same result as a
full rebuild; reopening the saved workspace gives identical results.

### Edge Cases

- Empty filter: every version of the searched scope (all branches by default), newest first.
- Filter values that match nothing (unknown role, provider, instrument, section): empty result, not an error.
- Versions saved before attribution was recorded (MG-378 "derived" metadata): matched by author type and time only;
  never by a provider they do not have.
- The initial version (no parent): compared with an empty song, so its material counts as changed.
- Merge versions: compared with their first parent (the version the merge was prepared on).
- A section filter naming a label used by two sections matches either section.
- Case: text filters ignore ASCII letter case and surrounding spaces.
- Time window with start after end: refused (invalid query), nothing searched.
- Limit: 1..1000 results per page; a cursor (the last sequence shown) continues the listing without duplicates or gaps.
- Read-only workspace: search works (reads only).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The person MUST be able to filter the version history by author kind (person, agent, system) and agent
  role.
- **FR-002**: The person MUST be able to filter by provider profile and by model label as recorded with the version.
- **FR-003**: The person MUST be able to filter by an inclusive time window on the version's creation time.
- **FR-004**: The person MUST be able to filter by instrument: a track identity, a track name or a General MIDI
  program; a version matches when its change touched that track (notes or track settings).
- **FR-005**: The person MUST be able to filter by section: a section label or start bar; a version matches when its
  changed notes, chords or section settings lie within that section in either the older or the newer version.
- **FR-006**: The person MUST be able to filter by decision kind recorded with the version (approve, merge, restore,
  promote, revise, lock, detach plan) and by reject (versions on which a proposal was rejected).
- **FR-007**: Filters MUST combine with AND; an optional branch restricts results to versions recorded on that branch.
- **FR-008**: Results MUST be ordered by the version sequence, newest first, identical for identical inputs; paging by
  cursor MUST neither repeat nor skip versions.
- **FR-009**: Searching MUST use an index of per-version facts so that a query reads only matching entries; the index
  MUST give exactly the same results as a full scan, and MUST be extendable incrementally as versions are added.
- **FR-010**: Searching MUST NOT write anything to the workspace and MUST work on read-only workspaces.
- **FR-011**: The studio MUST offer a keyboard-accessible history search window with these filters, listing results
  with time, author, provider, operation and a short change summary.

### Non-functional Requirements

- **NFR-001**: The search engine is part of the Qt-free core; no network; no schema migration.
- **NFR-002**: Indexing a 500-version history and answering a query completes within interactive time on the
  reference host (reported, not claimed for other hardware).
- **NFR-003**: No prompt text, transcripts, credentials or personal paths are indexed or shown.

### Non-goals

- Full-text search of prompts or transcripts; search over candidates that never became versions (MG-388 promotes
  them); persisting the index on disk; changing or deleting history.

### Error states

- `ws.search.query` invalid query (time window reversed, limit out of range, malformed cursor or filter);
  `ws.service.branch` unknown branch; `ws.store.*`, `ws.blob.*`, `ws.envelope.*` storage or damaged content.

### Data ownership

The workspace service and its store remain the only authority; the index is a derived, rebuildable read model owned by
its caller and never saved.

### Key Entities

- **History entry**: one version with its attribution (author kind, role, provider profile and model, operation,
  time), touched tracks (identity, name, program), touched sections (label, start bar), decisions and a change summary.
- **History query**: the filter set, optional branch, limit and cursor.
- **History index**: entries plus lookup lists per filter value, built from one consistent snapshot.

## Success Criteria *(mandatory)*

- **SC-001**: For 200 seeded random histories and queries, indexed results equal a full scan in content and order
  (100%).
- **SC-002**: Repeating a query, extending the index incrementally and reopening the workspace give identical ordered
  results (100% of tested cases).
- **SC-003**: Every filter category (agent, provider, time, instrument, section, decision) has planted positive and
  negative cases that pass.
- **SC-004**: Searching never changes the stored workspace (identical inventory before and after).

## Assumptions

- "Instrument" means the track a version changed, identified by stable track id, track name or GM program; the song has
  no other instrument identity.
- "Section" uses the song's section markers (label, start bar, length in bars) of the versions being compared.
- Default scope is all branches; most recent first matches the existing history list.
- The index lives in memory for the session window; rebuilding it is cheap enough that no persistence is needed.
