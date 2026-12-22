# Feature Specification: Revert an older edit and keep every later edit that does not overlap it

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1640 (ledger AC-5, source CAP-0229, owner-start): "Reverting an older edit keeps every later edit that does
not overlap it." Test `backlog.cap_0229.ac05_revert_older_edit_keeps_later`. Fail: revert rolls back the later edits
too.

Reading used: an "edit" is one stored version of a workspace song (one change: a hand edit, a recording, an accepted
proposal). Already on main for classic songs (no workspace): undo in a track or passage keeps later independent changes
(MG-1576, test `backlog.cap_0204.ac04_scoped_undo_keeps_independent_changes`). For workspace songs the studio refuses
it ("not available for a shared workspace song yet") and only whole undo or whole restore exist, which roll back later
versions too. This feature adds reverting one older version of a workspace song as one new version.

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: What does "before the version" mean when the version has several parents (a merge)? → A: Merge versions are
  refused (`ws.revert.version`); only versions with exactly one parent can be reverted.
- Q: Which kind of change is the new version? → A: A manual edit by the person (the same kind as a hand edit), so undo
  and redo treat it like any other edit; its reason text is "Revert version N".
- Q: Which tracks does the revert look at? → A: Every track present in both the version and its parent, using the same
  overlap rule as MG-1576. A version that added or removed a whole track is refused as an unsupported part ("track
  added or removed"), because the shared merge needs the track on both sides; a track removed later is an overlap.
- Q: Can an agent ask for a revert? → A: No; it is the person's change (agents propose, the person applies). An agent
  caller is refused with `ws.service.not_permitted`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Revert one old change and keep the later ones (Priority: P1)

A musician changed the bass in version 4, then edited the melody (version 5) and the drums (version 6). They decide the
bass change was wrong. Reverting version 4 puts the bass back as it was before version 4, keeps versions 5 and 6, and is
saved as a new version 7 that names version 4.

**Why this priority**: it is the acceptance.

**Independent Test**: build versions 4-6 on separate tracks, revert version 4, and compare: bass equals its state
before 4, melody and drums equal version 6, history grew by one.

**Acceptance Scenarios**:

1. **Given** versions 4 (bass), 5 (melody), 6 (drums), **When** version 4 is reverted, **Then** the new head's bass
   equals the bass before 4, its melody and drums equal version 6, and exactly one version was added.
2. **Given** the revert, **When** history is read, **Then** the new version says "Revert version 4" and names version 4.
3. **Given** version 4 changed notes only in bars 1-4 of a track and version 5 changed bars 9-12 of the same track,
   **When** 4 is reverted, **Then** bars 9-12 keep version 5's notes.

---

### User Story 2 - Overlapping later edits stop the revert (Priority: P1)

If a later version changed a note that the old version changed, the revert cannot keep both, so it is refused with a
list of where they overlap, and the song is unchanged.

**Why this priority**: it bounds "does not overlap"; a silent choice would lose work.

**Independent Test**: version 5 edits a note version 4 edited; the revert is refused, names the track, bar and pitch,
and writes nothing.

**Acceptance Scenarios**:

1. **Given** version 5 moved a note that version 4 added, **When** 4 is reverted, **Then** the revert is refused with
   the overlap listed and no version is added.
2. **Given** version 4 changed a song part this revert does not handle (tempo or meter, key, sections, chords, motifs,
   title or song notes), **When** it is reverted, **Then** it is refused naming that part and nothing is written.
3. **Given** a locked track or locked note would change, **When** it is reverted, **Then** it is refused as locked.
4. **Given** the head moved since the person read it, **When** the revert is sent with the old read, **Then** it is
   refused as stale.

### Edge Cases

- Reverting the first version (no parent): refused, there is nothing before it.
- Reverting a version from another branch: refused; only versions on the current branch's line can be reverted.
- Reverting a version whose song did not change (only its attached song-text plan changed): refused as nothing to
  revert.
- Reverting a lock change (track or note lock flags, region locks): refused as an unsupported part ("locks"); locks
  are changed by the person with the lock commands, never by a revert.
- Reverting a revert: allowed; it re-applies the original change when nothing overlaps.
- Region locks: a revert that changes material inside a region lock is refused, as for every versioned change.
- Classic songs (no workspace): unchanged; they keep MG-1576's track or passage undo.
- Stored songs replay unchanged: the revert writes an ordinary version; old versions are never edited.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The person MUST be able to revert one stored version of the current branch by its id.
- **FR-002**: The revert MUST return every note and track setting that version changed to its state before the
  version, and MUST keep every later change that touched other notes and settings.
- **FR-003**: The result MUST be stored as exactly one new version on the branch, by the person, labelled "Revert
  version N" and naming the reverted version.
- **FR-004**: When a later version changed any note or setting the reverted version changed, or a restored note would
  overlap a later note of the same pitch on the same track, the revert MUST be refused (`ws.revert.conflict`) listing
  up to 20 overlaps, and nothing MUST be written.
- **FR-005**: When the reverted version changed a song part other than track notes and track settings, or changed any
  lock (track or note lock flags, region locks), the revert MUST be refused (`ws.revert.unsupported_part`) naming the
  part.
- **FR-006**: The revert MUST be refused when the version is the first one or is not on the branch's line
  or a merge version (`ws.revert.version`), when the caller is an agent (`ws.service.not_permitted`), when it changed nothing in tracks (`ws.revert.nothing`), when the read is stale
  (`ws.service.stale`), and when locks or region locks would change (`ws.service.locked`).
- **FR-007**: The revert MUST make no network or provider call and MUST never edit a stored version.

### Key Entities

- **Revert request**: branch, the head read (token), the version to revert, the caller.
- **Revert result**: the new version, counts of notes restored and removed, tracks whose settings returned, label.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted three-version song, after reverting version 4: bass equals its pre-4 state, melody and
  drums equal version 6 (3 of 3 tracks as expected), and history grew by exactly 1.
- **SC-002**: The overlapping case is refused with at least 1 listed overlap and 0 versions added.
- **SC-003**: Each refusal in FR-005 and FR-006 adds 0 versions.
- **SC-004**: All stored versions keep their content hashes after every revert attempt.

## Assumptions

- The note and track-setting merge is the one MG-1576 uses for classic songs (same overlap rule), so both song kinds
  agree on what "overlap" means.
- The studio's "Revert this version" command in the history view, and enabling track or passage undo for workspace
  songs in the studio, are the GUI split MG-1640-gui (studio window slot).
- A command-line form is not part of this feature.
