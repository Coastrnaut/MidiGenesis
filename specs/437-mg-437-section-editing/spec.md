# Feature Specification: MG-437 Section editing

**Feature Branch**: `437-mg-437-section-editing`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-437 Section editing: Move, duplicate, resize and split sections with explicit note/harmony policy. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Preview then transactional commit; locked content preserved. Preserve existing functionality and approved Round 3 decisions."

**Dependency and workspace seam**: This feature depends on MG-436 (timeline navigation) and the MG-432..MG-436 read-only timeline. The timeline stays a read model: it never holds a second copy of the score. A section edit is computed on a copy of the song, shown as a preview, and committed through the existing studio document undo path as exactly one undo step. The workspace bridge (MG-327) will commit the same operation as one durable revision.

## Clarifications

### Session 2026-11-30

These were resolved autonomously as documented, reversible defaults (worktree agent rules). None of them is an owner approval, and no owner blocker was found.

- Q: How does a commit know that the song has not changed since the preview? → A: The preview records a fingerprint (content hash) of the song it was computed on; commit recomputes the fingerprint of the current song and refuses on any difference ("stale preview"). The workspace bridge (MG-327) will use the durable revision number for the same check.
- Q: Is a preview saved anywhere? → A: No. A preview is transient session state; only a committed edit reaches the song, the undo history, the recovery journal and the saved project.
- Q: When a section grows, where do the new bars go? → A: At the end of the section, empty; everything after it moves later by the added bars. Shrinking removes bars from the end.
- Q: What does "move" do when sections have gaps between them? → A: The moved section's bar range and the bar range between it and the target boundary swap places; gaps travel with the material that follows them. Everything outside the span is unchanged.
- Q: Does a refused edit partially apply the unlocked part? → A: No. Every edit is all or nothing; a refusal lists every locked item it would touch (up to 20, then a count) and changes nothing.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Move a section with its music (Priority: P1)

The musician decides the bridge should come before the second chorus. They pick the bridge, choose "move before chorus 2", and choose what happens to the notes and to the chords: they travel with the section (the default) or stay where they are. Before anything changes they see a preview: which sections move to which bars, how many notes and chords move, and whether anything is refused. They commit, and the song changes as one step they can undo.

**Why this priority**: Reordering sections is the most common arrangement edit, and the acceptance gate requires preview then commit.

**Independent Test**: On a fixture song with four sections, move section 3 before section 2. The preview equals the committed song exactly. Every note whose onset was in section 3 is now in its new bars with the same pitch, velocity, duration and identity. One undo restores the original song exactly.

**Acceptance Scenarios**:

1. **Given** sections A, B, C, D, **When** C is moved before B with notes and harmony following, **Then** the order is A, C, B, D, all section starts are contiguous as before, and the notes and chords of B and C have swapped bar ranges.
2. **Given** the same song, **When** C is moved with notes staying in place, **Then** only the section markers (and, if chosen, the chords) change, and every note is unchanged.
3. **Given** a preview, **When** the song changes before commit, **Then** the commit is refused as stale and nothing changes.

---

### User Story 2 - Locked material is never changed (Priority: P1)

The musician has locked the drum track and the chorus. When an edit would move, delete or add notes on a locked track, move a locked note or chord, or change a locked section, the preview says so, names what is locked, and the commit is not offered. Nothing is silently skipped.

**Why this priority**: The acceptance gate requires locked content to be preserved.

**Independent Test**: For every operation on a fixture with one locked track, one locked section, one locked note and one locked chord, an edit touching any of them is refused with a typed error naming it, and the song is byte-identical afterwards.

**Acceptance Scenarios**:

1. **Given** a locked section, **When** it is moved, resized or split, **Then** the edit is refused with "section locked".
2. **Given** a locked track with notes after the edited section, **When** an edit would shift those notes, **Then** the edit is refused and the locked track is named.
3. **Given** a locked track, **When** the notes stay in place (markers-only policy), **Then** the edit is allowed because no locked note changes.

---

### User Story 3 - Duplicate a section (Priority: P2)

The musician duplicates the chorus. A copy with the same length, label (marked as a copy), energy and tension targets is inserted directly after it. With the "follow" policy the notes and chords are copied with new identities; with the "stay" policy the new bars are empty. Everything after shifts later.

**Independent Test**: Duplicating a 4-bar section adds exactly its unlocked-track notes again 4 bars later with new note identities, and every later note moves 4 bars later.

---

### User Story 4 - Resize and split (Priority: P2)

The musician lengthens the verse by two bars (empty bars at its end) or shortens it by one bar. Shortening removes the music in the removed bars and shortens notes that would cross the new end, and the preview counts exactly how many notes are removed or shortened. They can also split a long section into two at a bar inside it; splitting moves no music.

**Independent Test**: Shrinking a section by one bar removes exactly the unlocked notes whose onset lies in that bar, truncates crossing notes to the new end, and shifts every later note one bar earlier. Splitting a section at bar k yields two sections whose bars sum to the original and leaves notes and chords byte-identical.

### Edge Cases

- A move target inside the moved section, a section index out of range, a zero or negative size, or a split point at the section start or end is refused with a typed error.
- Sections that overlap each other cannot be edited (refused, "sections overlap"), because ownership of bars would be ambiguous.
- Bars of different length (meter change) anywhere from the first affected bar to the end of the song: the edit is refused ("meter varies") when notes or harmony follow, because shifting by whole bars would no longer be exact. A markers-only edit (both policies "stay in place") is exact in bars and is allowed. Meter changes before the first affected bar are fine.
- Tempo changes are part of the song's time map, not of a section; they stay at their absolute positions and the preview says so when the affected range contains one.
- Key changes follow the harmony policy (they are bar-anchored harmony).
- A chord that starts in a section belongs to that section; a chord crossing a shrink point is shortened, and one whose onset is removed is deleted.
- A note that starts in a section belongs to that section, even if it sounds past the end.
- Duplicated notes are new notes (new identities) and are not locked.
- Gaps between sections are kept as they are and move with the content after them.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST support four section operations: move (before another section or to the end), duplicate (inserted after the original), resize (new length in bars, at least 1) and split (at a bar strictly inside the section).
- **FR-002**: Each operation MUST take an explicit note policy (follow the section, or stay in place) and an explicit harmony policy (follow the section, or stay in place) that covers chords and key changes. Defaults: both follow.
- **FR-003**: Ownership MUST be by onset: a note, chord or key change belongs to the section whose bar range contains its start.
- **FR-004**: Every operation MUST first produce a preview: the resulting song plus a summary (sections before and after, counts of moved, copied, removed and shortened notes and chords, tempo-map notices, and any refusal with its reason). The preview MUST NOT change the song.
- **FR-005**: Commit MUST apply the same operation to the song it was previewed on, as one undo step, and MUST produce exactly the previewed result. If the song's fingerprint differs from the one recorded by the preview, the commit MUST be refused as stale. Previews are never persisted.
- **FR-006**: An operation MUST be refused (fail closed, song unchanged) if it would move, resize or split a locked section; move, shorten or delete a locked note or locked chord; or add, remove, move or shorten any note of a locked track.
- **FR-007**: Notes and chords outside the affected range, and every attribute of moved material other than its time position, MUST stay exactly as they were.
- **FR-008**: The operations MUST be deterministic and MUST NOT require a GUI, the network or an audio device.
- **FR-009**: A keyboard-operable studio panel MUST offer section choice, operation, target or size, both policies, Preview and Commit, with an accessible name for every control and the preview summary as readable text. The panel is not docked in this feature.

- **FR-010**: A preview on a song of about 10,000 notes MUST complete in under one second on the reference machine, so preview is usable interactively.
- **FR-011**: Section editing MUST involve no provider, network, transcript or personal data; the only data touched is the song itself.

### Key Entities

- **Section edit request**: operation, section index, target (destination section index, new length or split offset), note policy, harmony policy.
- **Section edit preview**: base song fingerprint, resulting song, summary counts, notices and refusal.
- **Ownership**: the onset rule that assigns notes, chords and key changes to sections.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every operation and policy combination on the fixture songs, the committed song equals the preview exactly, and one undo restores the original exactly (0 differences).
- **SC-002**: 100% of edits that would touch locked material are refused, and in each refused case the song is unchanged.
- **SC-003**: Notes and chords outside the affected range show 0 differences; moved material differs only in time position.
- **SC-004**: A stale commit is refused in 100% of tested cases.
- **SC-005**: 100% of the panel's controls have accessible names and are reachable by keyboard.

## Assumptions

- Sections are edited as whole bars; partial-bar edits are a non-goal.
- Tempo changes are not moved (they belong to the song time map). The meter must be uniform over the affected range; otherwise the edit is refused rather than approximated.
- Duplicated sections are labelled "<label> (copy)" and keep the original type, energy and tension targets.
- Split halves are labelled "<label>" and "<label> (2)"; a chord crossing the split point is left unchanged.
- Non-goals: regenerating music for new bars, crossfades or transitions between moved sections, drag gestures on the timeline view (the panel and the command layer come first), docking the panel (the lead docks it later).
