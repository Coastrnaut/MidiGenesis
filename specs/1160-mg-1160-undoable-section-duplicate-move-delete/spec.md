# Feature Specification: Undoable section duplicate, move and delete

**Feature Branch**: `round8/specs-s45` (spec folder `specs/1160-mg-1160-undoable-section-duplicate-move-delete`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1160 (engineering allocation draft alloc-eng.md, origin NEW-5, after the MG-1061/MG-1066 audit; priority
P2; batch S5). Scope as drafted: section edit operations with exact undo, with locks and controller state preserved.
Acceptance as drafted: `workspace.section_ops_undo`: duplicate, move or delete followed by undo restores the exact
revision hash; a locked track is refused. Predecessors: MG-1066 (eight-bar source to song), MG-1061 (read-only
RegionContext). Existing behaviour (MG-437 section editing): move, duplicate, resize and split of sections with
explicit content policies (material follows the section or stays in place), fail-closed locks (`section.locked`, song
unchanged) and stale-preview refusal (`section.stale_preview`), committed as one studio undo step or one workspace
revision; there is no delete operation today. Workspace rules (Studio 2.0): one durable Song Workspace Service,
atomic validated commits, lock checks, stale revision refusal; every person edit is its own undo step.

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: What exactly is compared as "the exact revision hash" after undo? → A: The content hash of the song snapshot at the
  branch head (the workspace's existing revision content hash). Undo follows the workspace's existing undo model, so
  the revision id may differ, but the content hash after undo must equal the content hash before the operation.
- Q: Does delete offer a "keep material in place" policy like move and duplicate? → A: No. Delete always removes the
  material owned by the deleted bars (onset-bar rule); to keep material, the person moves it first. This keeps delete
  simple and its undo exact.
- Q: What happens to meter (time-signature) changes inside deleted bars? → A: They are removed with the bars like tempo
  changes, later ones move earlier, a notice lists them, and undo restores them exactly; the existing
  `section.meter_varies` refusal still applies when bar lengths differ from the first affected bar onward.
- Q: How do the CLI and MCP reach delete? → A: Delete is added as a fourth operation of the existing section-edit command
  and request (beside move, duplicate, resize and split). Through MCP it follows the existing staged-proposal rule:
  an agent's delete is a proposal that changes the song only after the person approves it.
- Q: Does a lock on a track also protect its controller lanes? → A: Yes. Any added, removed or moved controller event on
  a locked track counts as a change to that track and is refused with `section.locked` (MG-437 rule, now also for
  delete).

## User Scenarios & Testing *(mandatory)*

The users are a songwriter arranging a song in the studio (or an agent through the CLI or MCP) who duplicates, moves
or deletes whole sections and expects one undo to bring back exactly what was there.

### User Story 1 - Delete a section, and undo it exactly (Priority: P1)

The person deletes a section (for example the second verse); its bars and the material that starts in them are
removed and later sections move earlier. One undo restores the song exactly, including controller lanes, chords, key
changes and section labels.

**Why this priority**: delete is the missing operation (MG-437 has none) and the riskiest one to undo.

**Independent Test**: delete a section in a fixture workspace, undo, compare the revision hash with the one before.

**Acceptance Scenarios**:

1. **Given** a song with sections intro, verse, chorus, verse, chorus, **When** the second verse is deleted, **Then**
   the song has four sections, later material starts earlier by the deleted bar count, and the change is one revision.
2. **Given** that delete, **When** the person undoes once, **Then** the workspace's revision hash equals the hash before
   the delete.
3. **Given** a section containing material on a locked track, **When** delete is requested, **Then** it is refused with
   `section.locked` and the song is unchanged.

---

### User Story 2 - Duplicate and move undo exactly (Priority: P1)

Duplicate and move (from MG-437) are each one undo step whose undo restores the exact prior revision hash, including
controller events (CC, pitch bend, aftertouch) owned by the moved or copied bars.

**Why this priority**: NEW-5 asks for exact undo across all three operations, proven by hash, not by eye.

**Independent Test**: duplicate then undo, move then undo; hashes equal the originals.

**Acceptance Scenarios**:

1. **Given** a song with controller lanes in the chorus, **When** the chorus is duplicated and then undone, **Then** the
   revision hash equals the original.
2. **Given** a move of the bridge before the first chorus, **When** undone, **Then** the revision hash equals the
   original.
3. **Given** duplicate, then move, then delete, **When** undone three times, **Then** each step's hash matches the
   corresponding earlier revision, and redo three times reaches the final hash again.

---

### User Story 3 - Same behaviour from studio, CLI and MCP (Priority: P2)

The three operations and their undo are available through the one workspace service, so the studio, the CLI and MCP
give the same result and the same refusals.

**Why this priority**: one durable service is a standing rule; no competing edit paths.

**Independent Test**: the same request through the CLI and through the service gives identical revision hashes.

**Acceptance Scenarios**:

1. **Given** the same song and request, **When** run through the CLI and through the service directly, **Then** the
   resulting revision hashes are identical.
2. **Given** a stale base revision, **Then** every path refuses with the stale-revision error and changes nothing.

### Edge Cases

- Deleting the only section: refused (`section.last_section`); a song keeps at least one section.
- Deleting a section whose bars hold a tempo change: the tempo change is removed with the bars, and later tempo changes
  move earlier; a notice lists it. Undo restores it exactly.
- Material that starts in the deleted bars but ends after them: removed with its section (ownership by onset bar,
  MG-437 rule); a notice lists the count.
- Locked section (not only locked track): refused like a locked track.
- Meter varies from the first affected bar onward: refused (`section.meter_varies`, MG-437 rule).
- Undo after a save and reopen: undo history follows the workspace's existing persistence rules; the exact-hash
  guarantee holds within the persisted history.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The project MUST add a section delete operation with the MG-437 ownership rule (by onset bar), lock
  rules and stale-preview refusal.
- **FR-002**: Delete MUST remove the section's bars and owned material (notes, controller events, chords, key changes,
  tempo changes) and shift later material earlier by the deleted length, with a summary of counts and notices.
- **FR-003**: Duplicate, move and delete MUST each commit as exactly one revision and one undo step.
- **FR-004**: Undo of any of the three MUST restore a revision whose hash equals the revision before the operation;
  redo MUST restore the hash after it.
- **FR-005**: Any operation that would change material on a locked track or a locked section MUST be refused with
  `section.locked` and leave the song unchanged.
- **FR-006**: Deleting the last remaining section MUST be refused with `section.last_section`.
- **FR-007**: The operations MUST be available through the workspace service to the studio, CLI and MCP with identical
  results and refusals.
- **FR-008**: `workspace.section_ops_undo` MUST cover: delete+undo, duplicate+undo, move+undo, the three-step chain with
  undo and redo, a locked-track refusal, a locked-section refusal, last-section refusal and stale-revision refusal.

- **FR-009**: "Revision hash" MUST mean the song snapshot content hash at the branch head; after undo it MUST equal the
  hash before the operation, whatever revision id the undo produces.
- **FR-010**: Delete MUST NOT offer a keep-in-place content policy; owned material is always removed.
- **FR-011**: Meter changes inside deleted bars MUST be removed with them, later ones shifted, listed in a notice and
  restored exactly by undo; `section.meter_varies` MUST still apply.
- **FR-012**: Delete MUST be a fourth operation of the existing section-edit command and request; through MCP it MUST be
  a staged proposal applied only after the person's approval.
- **FR-013**: Controller events on a locked track MUST be protected by the lock like notes (`section.locked`).

### Key Entities

- **Section operation**: kind (duplicate, move, delete), section, destination (move), content policies, base revision.
- **Revision hash**: the workspace's content hash of a revision, used to prove exact undo.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of operation-then-undo cases restore the exact prior revision hash.
- **SC-002**: 100% of lock and last-section cases are refused with the song unchanged (hash equal).
- **SC-003**: CLI and service paths give identical hashes on 100% of the test requests.
- **SC-004**: Every operation is exactly one undo step (count of undo entries increases by 1).

## Assumptions

- MG-437's preview/commit model and content policies are reused; delete has no content policy (owned material is
  removed).
- MG-1061 and MG-1066 have landed, and their audit confirmed no other path edits sections outside the service.
- The revision hash is the existing workspace content hash; no new hashing is introduced.
