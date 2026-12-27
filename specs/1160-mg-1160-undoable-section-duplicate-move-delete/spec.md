# Feature Specification: Undoable section duplicate, move and delete

**Feature Branch**: `feat/b1000-studio-edit-2` (spec folder `specs/1160-mg-1160-undoable-section-duplicate-move-delete`)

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
- Q: What happens to meter (time-signature) changes inside deleted bars? → A: Like tempo and key changes (see Session
  2026-12-12); the existing `section.meter_varies` refusal still applies when bar lengths differ from the first affected
  bar onward.
- Q: Does a lock on a track also protect its controller lanes? → A: Yes. Any added, removed or moved controller event on
  a locked track counts as a change to that track and is refused with `section.locked` (MG-437 rule, now also for
  delete).

### Session 2026-12-12

- Q: Which ways into the program offer delete? → A: The Section editing panel of the window. Neither the CLI nor MCP has a section
  edit command today (only the window calls it), so a route through them is a separate item and out of scope here.
- Q: A deleted section changed the tempo, the key, an instrument, the volume or the pedal, and the music after it relied on
  that. What happens? → A: The music after the cut keeps its settings: the last setting of each kind made inside the deleted
  bars moves to the first bar after the cut, unless that bar sets its own or the setting was already in effect before the section.
  The summary lists this. When nothing follows, the settings go with the bars.
- Q: Can a section be moved across a change of metre? → A: No, this stays refused with a plain reason (lead decision).
- Q: What are the markers and the lyrics of a song here? → A: Its markers are its sections. A song holds no lyrics, so there are
  none to remove or bring back; if lyrics are added to songs later, they must join the deleted material.

### Session 2026-12-23

Repair of the independent checklist reader (reader ae11, 2026-12-23; decision 446, A3), no questions asked.

- Q: Which scenario checks FR-014 (the pickup sentence of the preview)? → A: User Story 1 scenario 4: a pickup on the last
  beat before the deleted section stays before the cut, one into the next section goes, each said in one sentence.

### Session 2026-12-25

Checklist repair (requirements review of 2026-12-25, gate 6): FR-011 and the `section.meter_varies` rule read as a
contradiction. The answers below write down what is built at c4f3744e99; each is a reversible lead decision (no one asked).

- Q: For a delete, which bar is "the first affected bar" of the `section.meter_varies` rule? → A: The first bar of the
  deleted section. The delete is refused when any metre change after that bar, up to the end of the song, gives bars of
  another length than that first bar; metre changes before the section do not count.
- Q: Which metre change inside the deleted bars can then move to the cut (FR-011)? → A: Only one that leaves the bars of
  one length: a metre set on the section's first bar whose bar length runs on to the end of the song, or a later one in
  the section with the same bar length (for example 4/4 to 2/2). A metre change inside the section that changes the bar
  length is always refused with `section.meter_varies`, so nothing of it is carried.
- Q: What does User Story 3 check for the metre? → A: A new scenario 4: a section that changes the metre but keeps the bar
  length is deleted, and the bar after the cut has that metre; a section whose metre change gives bars of another length is
  refused with `section.meter_varies` and the song is unchanged. Scenario 3 gets its missing "When".

## User Scenarios & Testing *(mandatory)*

The user is a songwriter arranging a song in the studio who duplicates, moves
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
4. **Given** a pickup on the last beat before the deleted section, **When** the delete is previewed, **Then** one sentence
   says that it stays before the cut; **Given** a pickup into the next section, **Then** one sentence says that it goes.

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

### User Story 3 - The music after the cut sounds as before (Priority: P1)

After a delete, the sections that follow still have the tempo, key, instrument, volume and pedal state they had.

**Why this priority**: without it, deleting a verse that carries a tempo or instrument change alters every later section.

**Independent Test**: delete a section that sets a tempo, an instrument and the pedal; read the state at the first bar after it.

**Acceptance Scenarios**:

1. **Given** a verse that sets a new tempo and instrument, **When** it is deleted, **Then** the chorus after it starts with that
   tempo and instrument and the summary says that settings were kept.
2. **Given** a pedal pressed before the verse and released in it, **When** the verse is deleted, **Then** the pedal is released at the cut.
3. **Given** a last section that sets a tempo, a key and an instrument, **When** it is deleted, **Then** none of its
   settings stays in the song.
4. **Given** a section that changes the metre but keeps the bar length (4/4 to 2/2), **When** it is deleted, **Then** the
   bar after the cut has that metre; **Given** instead a section whose metre change gives bars of another length (4/4 to
   3/4), **When** its delete is requested, **Then** it is refused with `section.meter_varies` and the song is unchanged.

### Edge Cases

- Deleting the only section: refused (`section.last_section`); a song keeps at least one section.
- A tempo, metre or key change inside the deleted bars: see User Story 3 (a metre change only when the bars keep one length,
  scenario 4); later changes move earlier with their bars. Undo restores all of them exactly.
- Material that starts in the deleted bars but ends after them: removed with its section (ownership by onset bar,
  MG-437 rule); a notice lists the count.
- Locked section (not only locked track): refused like a locked track, whether it is the deleted one or a later one that would
  move. The same holds for locked notes, chords and locked ranges of bars.
- A note that started before the section and sounds into it ends that much earlier (MG-437 rule for shortened sections).
- Meter varies from the first affected bar onward: refused (`section.meter_varies`, MG-437 rule). For a delete the first
  affected bar is the first bar of the deleted section (Clarification 2026-12-25).
- Undo after a save and reopen: undo history follows the workspace's existing persistence rules; the exact-hash
  guarantee holds within the persisted history.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The project MUST add a section delete operation with the MG-437 ownership rule (by onset bar), lock
  rules and stale-preview refusal.
- **FR-002**: Delete MUST remove the section, its bars and the material that starts in them (notes, controller events, chords) and
  move everything later earlier by the deleted length, with a summary of counts and notices.
- **FR-003**: Duplicate, move and delete MUST each commit as exactly one revision and one undo step.
- **FR-004**: Undo of any of the three MUST restore a revision whose hash equals the revision before the operation;
  redo MUST restore the hash after it.
- **FR-005**: Any operation that would change material on a locked track or a locked section, and a delete that would change a locked
  note, chord or range, MUST be refused with
  `section.locked` and leave the song unchanged.
- **FR-006**: Deleting the last remaining section MUST be refused with `section.last_section`.
- **FR-007**: Delete MUST be offered in the Section editing panel beside the existing operations, with preview, commit and refusal text
  as for them.
- **FR-008**: `workspace.section_ops_undo` MUST cover: delete+undo, duplicate+undo, move+undo, the three-step chain with
  undo and redo, a locked-track refusal, a locked-section refusal, last-section refusal and stale-revision refusal.

- **FR-009**: "Revision hash" MUST mean the song snapshot content hash at the branch head; after undo it MUST equal the
  hash before the operation, whatever revision id the undo produces.
- **FR-010**: Delete MUST NOT offer a keep-in-place content policy; owned material is always removed.
- **FR-011**: The last tempo, metre, key, instrument, controller, pitch-bend and channel-pressure setting made inside the deleted bars
  MUST take effect at the first bar after the cut when music follows, that bar does not set its own, and the setting differs
  from the one in effect before the section; a notice MUST say so. Material on any track counts as music that follows, since tracks can
  share a channel. Settings that only work in order keep it: a bank that a program at the cut needs comes one tick before the cut (at
  the start of the song: first at tick 0), and parameter numbers with their data stay as the whole sequence made in the bars. When the
  first bar goes, the key becomes the song's own key, as the tempo does. `section.meter_varies` MUST still apply: the delete is
  refused when a metre change after the first bar of the deleted section, up to the end of the song, gives bars of another
  length than that first bar, so a metre is carried to the cut only when the bar length stays the same (Clarification
  2026-12-25).
- **FR-012**: Moving or duplicating a section where bars of different length follow MUST stay refused with a message that names the bar
  of the metre change.
- **FR-014**: The preview of a delete MUST say in one sentence when a pickup into the deleted section stays before the cut, or a pickup into
  the next section goes with the deleted bars. A pickup is a note on the last beat of a bar that is empty before it, followed by a
  note on the bar line, on a track other than drums.
- **FR-013**: Controller events on a locked track MUST be protected by the lock like notes (`section.locked`).

### Key Entities

- **Section operation**: kind (duplicate, move, delete), section, destination (move), content policies, base song.
- **Revision hash**: the workspace's content hash of a revision, used to prove exact undo.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of operation-then-undo cases restore the exact prior revision hash.
- **SC-002**: 100% of lock and last-section cases are refused with the song unchanged (hash equal).
- **SC-003**: After a delete, the settings in effect at the first later bar equal those before it in 100% of the test songs.
- **SC-004**: Every operation is exactly one undo step (count of undo entries increases by 1).

## Assumptions

- MG-437's preview/commit model and content policies are reused; delete has no content policy (owned material is
  removed).
- One-shot controller messages (reset, all notes off) and key pressure of single notes are not settings and are not carried.
- The revision hash is the existing workspace content hash; no new hashing is introduced.
