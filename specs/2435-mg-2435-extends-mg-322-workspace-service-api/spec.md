# Feature Specification: Workspace service API residual checks (MG-2435, extends MG-322)

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-2435, a rule-8 addition to the passed MG-322 (single durable workspace service). AC-1: a restore from a checkpoint record, part-approval parity between the command line and the studio, opening a copied song folder, and the canonical path including a `/tmp` path. AC-2: one specific stale-token assertion (no either/or), the lock check on every mutation, and a published snapshot that no adapter can change. AC-3: the studio command dispatcher's fixed refusal order unknown, disabled, no_song, read_only, stale (MG-392). Test first; the product changes only where a check finds a fault. Owner-start.

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: Which entries count as "mutation entries that can change locked material"? → A: commit, commitSequence and restore (undo, redo, restore kinds). createBranch, createBranchFromVersion and checkpoint only copy or record and change no material on an existing branch; the test asserts they are not refused for a lock (FR-006).
- Q: What does part-approval parity compare, given that part selection has no command-line entry today? → A: Both front ends end in the same promotion staging call; parity compares a whole-proposal accept through the command-line entry with the studio entry, and a part selection previewed and accepted through the shared selection call against the same selection staged directly; both pairs give byte-identical heads. No new command-line command is added (FR-002).
- Q: How is the dispatcher order tested? → A: One table over all 10 pairs of the five reasons (plus the all-five case) for each of the five sources, extending the MG-392 check's precedence rows without editing them (FR-008).

### Session 2026-12-31

Documented defaults of the builder, found while the tests were written (each can be undone).

- Q: Is a symbolic link in a parent folder refused on Windows too? → A: No. The platform seam (lead decision 2026-12-07, MAC-RUN-010; held by core.r7_platform_seam) gives Windows the path as it is, and refusing it there would shut people out of songs they can open today. On Windows the test asks for the same song, never a second one. macOS refuses and names the link; Linux refuses with the same code and SQLite's own words (FR-004). The lead accepted this as a reversible lead decision on 2026-12-31.
- Q: Can "no song" and "read-only" hold together in the dispatcher? → A: No: only a published song can be read-only. That pair is asked with nothing published and must give no_song (FR-008).
- Q: Is restoring the version that is already the head refused? → A: No, it is accepted, with no product change (lead ruling 608, 2026-12-31). MG-322 FR-009 exempts restore, undo, redo and merge from ws.service.noop. This spec had said "refused"; the test found the difference.
- Q: Which entries were added since this spec was written? → A: commitOnNewBranch (MG-4109) and commitSequenceOnNewBranch (MG-4256) can also change locked material, so the test asks them too; commit sequence and restore are also asked with an old token (FR-005, FR-006).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Restore, parity and opening behave the same everywhere (Priority: P1)

A person who recovers from a checkpoint, accepts part of a proposal, or opens a copied song folder gets the same result whichever
front end they use, and the song keeps the same identity whatever path names it.

**Why this priority**: AC-1; the single durable service promise depends on it.

**Independent Test**: In one temporary song: take a checkpoint, commit two more changes, restore the checkpoint's revision and get
its exact score; accept the same part selection through the command-line path and the studio path on two equal songs and get
byte-identical heads; copy the song folder, open the copy and read the same head; open the song through a second spelling of its
path (a relative path, a trailing separator, and on macOS a `/tmp/...` path) and get the same canonical path and head.

**Acceptance Scenarios**:

1. **Given** a checkpoint record, **When** its revision is restored, **Then** the head score equals the checkpointed score byte for byte, and the restore is a new revision (history is kept).
2. **Given** two equal songs and the same proposal (whole, or a part selection), **When** one is accepted through the command-line entry (or the shared selection call) and the other through the studio entry, **Then** both heads have the same score bytes and the same revision kind.
3. **Given** a closed song folder copied elsewhere, **When** the copy is opened, **Then** it opens, its head equals the original's, and a commit to the copy leaves the original unchanged.
4. **Given** two spellings of one song path, **When** both are opened in turn, **Then** both report the same canonical path; a path through a symbolic link that is not the platform's own `/tmp`, `/var` or `/etc` mapping is refused with ws.store.permission on macOS (naming the link) and Linux; Windows opens the same song.

---

### User Story 2 - Refusals are exact (Priority: P1)

A stale base token, a lock and a published snapshot must each give one fixed answer, so callers and tests can rely on them.

**Why this priority**: AC-2.

**Independent Test**: A commit with an outdated token is refused with exactly ws.service.stale. Each mutation that can change material (commit, commit sequence, restore) is refused with exactly ws.service.locked, and the head is unchanged. A snapshot handed to one adapter is unchanged after another adapter commits.

**Acceptance Scenarios**:

1. **Given** a token one revision behind the head, **When** it is used to commit, **Then** the refusal is ws.service.stale and nothing else.
2. **Given** locked notes, **When** each mutation entry that can change them is called, **Then** each is refused with ws.service.locked and the head and revision count are unchanged.
3. **Given** a snapshot taken before a commit by another adapter (command line, studio, tool server), **When** the commit lands, **Then** the earlier snapshot's score, token and revision are unchanged.

---

### User Story 3 - The dispatcher refuses in a fixed order (Priority: P2)

When several reasons to refuse a studio command hold at once, the person always sees the first in the fixed order unknown,
disabled, no_song, read_only, stale.

**Why this priority**: AC-3.

**Independent Test**: For every pair of reasons that can hold together, from each of the five command sources, the refusal code is the earlier one in the order and no handler runs.

### Edge Cases

- Restore of a checkpoint whose content is already the head's: accepted and written as a new version with the same content (MG-322 FR-009 exempts restore from ws.service.noop), as today.
- The test machine does not permit creating a symbolic link (Windows without the privilege): the link row is skipped with a printed note and the other rows still run.
- A copied folder still open in the original process: the copy opens on its own file; the original is not locked by it.
- A mutation entry that cannot touch locked material (create branch only copies): it is not refused, and the test records this as expected.
- unknown together with any other reason: unknown wins (the command cannot be looked up).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): Restoring a checkpoint record's revision MUST give its exact score as a new revision.
- **FR-002** (AC-1): The command-line and studio part-acceptance entries MUST give byte-identical heads for the same song, proposal and selection.
- **FR-003** (AC-1): A copied, closed song folder MUST open with the original's head, and changes to either MUST NOT reach the other.
- **FR-004** (AC-1): Different spellings of one song path (relative, trailing separator, and the platform's `/tmp` mapping) MUST open the same song: the same workspace id and the same head ("one canonical path"; no path accessor is added); a symbolic link in a parent folder (other than the platform's own mapping) MUST be refused with ws.store.permission on macOS and Linux, and MUST open the same song on Windows.
- **FR-005** (AC-2): A stale base token MUST give exactly ws.service.stale on commit and stage.
- **FR-006** (AC-2): Every mutation entry that can change locked material MUST refuse with exactly ws.service.locked and leave the head unchanged.
- **FR-007** (AC-2): A snapshot handed out MUST stay unchanged after any later commit from any adapter.
- **FR-008** (AC-3): The dispatcher MUST refuse in the order unknown, disabled, no_song, read_only, stale, for every pair, from all five sources, with no handler run.
- **FR-009**: Stored songs MUST replay unchanged; no schema or stored field changes.

### Key Entities

- **Checkpoint record**: id, branch, revision, optional session and draft, reason, time (existing).
- **Refusal order**: the five dispatcher codes in fixed order (existing, MG-392).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The four AC-1 checks pass (tests `backlog.r8_162.ac01_checkpoint_restore`, `backlog.r8_162.ac01_cli_studio_parity`, `backlog.r8_162.ac01_copied_folder_and_path`).
- **SC-002**: The stale check names exactly one code, and all lockable mutation entries refuse (test `backlog.r8_162.ac02_stale_locks_immutable`).
- **SC-003**: Every refusal pair gives the earlier code from all five sources, with 0 handler calls (test `backlog.r8_162.ac03_dispatcher_refusal_order`).
- **SC-004**: The gated MG-322 and MG-392 tests still pass unchanged.

## Assumptions

- The gated MG-322 and MG-392 tests are not edited; the new checks live in new test programs.
- Test first: if a check fails on the current product, the fix is the smallest change in the service that makes it pass, recorded in the plan.
- The macOS `/tmp` case runs only where the platform maps `/tmp`; elsewhere that row checks that the path is returned unchanged.
