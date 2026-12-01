# Feature Specification: MG-439 Harmony lane

**Feature Branch**: `439-mg-439-harmony-lane`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-439 Harmony lane: Display chords/key changes aligned to bars and editable inspector. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: No stale chord references; locking and preview enforced. Preserve existing functionality and approved Round 3 decisions."

**Dependency and workspace seam**: Depends on MG-438. The harmony lane is a read model derived from the song's chords and key changes; it never stores a second copy. Harmony edits are previewed and then committed through the studio document as one undo step, the same path the workspace bridge (MG-327) will use as one durable revision.

## Clarifications

### Session 2026-11-30

These were resolved autonomously as documented, reversible defaults (worktree agent rules). None of them is an owner approval, and no owner blocker was found.

- Q: Is a chord reference stale only when that chord changed, or when anything in the song changed? → A: When anything in the song changed (song fingerprint), plus an explicit identity check of the chord (position, start, length, symbol). This is strict but never wrong. The panel rebuilds its references after every change, so the musician only re-selects when someone else edited in between.
- Q: Where can a chord start? → A: On any beat of the meter in force (whole beats, 1-based in the display). The length is whole beats, at least 1.
- Q: What does the inspector do with the Roman numeral? → A: It keeps it when only timing or lock changes. A symbol change clears it, following the existing chord edit rule, and the lane then shows it as unknown.
- Q: Does a key change edit alter chords or notes? → A: No. It changes only the key list. Chords keep their symbols, and the lane shows the new key in force.
- Q: Are previews persisted? → A: No. Only committed edits reach the song, the undo history and the saved project.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See the harmony against the bars (Priority: P1)

The musician sees every chord and every key change in a lane with bar and beat positions: "bar 5 beat 1, Dm7 (ii7), 2 bars, key C major". Each chord's length, lock state and the key in force at its start are shown in words. Chords that overlap another chord or have no length are flagged. A screen reader user gets the same list as text.

**Why this priority**: Displaying harmony aligned to bars is the feature's core.

**Independent Test**: For a fixture with a meter change, a key change and five chords, the lane positions equal an independent bar/beat computation from the time map, and the key shown for each chord is the latest key change at or before its bar (or the song key).

**Acceptance Scenarios**:

1. **Given** a chord starting on beat 3 of bar 2 in 3/4, **When** the lane is built, **Then** it reads "bar 2 beat 3".
2. **Given** a key change at bar 9, **When** a chord starts at bar 9, **Then** its key is the new key; a chord in bar 8 shows the old key.

---

### User Story 2 - Edit a chord through the inspector with preview (Priority: P1)

The musician selects a chord, changes its symbol from "Dm7" to "Dm9" or its length, sees a preview of exactly what will change (and which bars a later regeneration would be allowed to touch), and commits it as one undo step. Locked chords cannot be changed except to unlock them. Adding, deleting and locking chords, and adding, changing or removing key changes work the same way.

**Why this priority**: Acceptance requires locking and preview to be enforced.

**Independent Test**: Every edit kind previews a result identical to the committed song; any edit of a locked chord except unlocking is refused with the song unchanged; invalid chord symbols and key names are refused.

---

### User Story 3 - Never act on a chord that is no longer there (Priority: P1)

The musician selected a chord, then an agent or another edit changed the harmony (a chord was deleted or moved). Committing the inspector's edit is refused as stale instead of changing a different chord, and the lane refreshes so the musician can re-select.

**Why this priority**: "No stale chord references" is the acceptance gate.

**Independent Test**: A chord reference taken before a change that deletes, moves or re-symbols that chord, or any other change to the song, is refused on commit; references taken after the change work.

### Edge Cases

- Empty harmony: the lane says "No chords" and offers "Add chord".
- Chord symbols that do not parse are refused with the parser's message, so nothing changes.
- A key change with an unknown scale name or a tonic outside 0..11 is refused. Setting a key at a bar that already has a key change replaces it (one key per bar); setting it at bar 1 changes the song key.
- A chord length of zero or less is refused. Chords may overlap only if they did before the edit: the edit refuses to create a new overlap.
- A chord that starts before bar 1 or at a position that the time map cannot express is refused.
- Unlocking a locked chord is allowed and is itself one undo step. Locking is also allowed.
- Deleting a chord shifts the indices of later chords. References are by identity check, not by position alone, so they are detected as stale.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The lane MUST list every chord in time order with bar and beat position (from the song's time map), length in beats, symbol, Roman numeral (when known), lock state, the key in force, and flags for overlapping or zero-length chords.
- **FR-002**: The lane MUST list every key change with its bar and key name, and the song's starting key.
- **FR-003**: Every harmony edit MUST be addressed by a reference that identifies the chord (position in the list, start, length and symbol) and the song version it was taken from. A commit MUST be refused as stale when the reference no longer matches the current song.
- **FR-004**: Edit kinds: set symbol, set start and length (whole beats), add chord, delete chord, lock or unlock, set or remove a key change. Each MUST be previewed (resulting harmony, a summary, and the bar region a later regeneration would be authorized to change) before commit.
- **FR-005**: Commit MUST produce exactly the previewed song as one undo step. Refusals MUST leave the song unchanged.
- **FR-006**: Edits to a locked chord other than lock/unlock MUST be refused. Deleting a locked chord MUST be refused.
- **FR-007**: Harmony edits MUST NOT change any note, track, section or tempo.
- **FR-008**: The lane and the edits MUST NOT require a GUI, the network or an audio device.
- **FR-009**: A keyboard-operable studio panel MUST show the lane as a list (screen-reader readable) with an inspector, preview and commit, with an accessible name for every control. Not docked in this feature.

- **FR-010**: The harmony lane MUST involve no provider, network, transcript or personal data.

### Key Entities

- **Harmony lane**: chord items and key items derived from one song version.
- **Chord reference**: index, start, length, symbol and song fingerprint.
- **Harmony edit**: kind, reference, new values.
- **Harmony preview**: resulting song, summary, authorized regeneration region, base fingerprint.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Lane positions and keys match an independent computation for 100% of fixture chords.
- **SC-002**: 100% of stale references (deleted, moved, re-symbolled chord, or any other song change) are refused; the song is unchanged.
- **SC-003**: 100% of non-lock edits to locked chords are refused; previews equal commits; undo restores the song exactly.
- **SC-004**: Notes, tracks, sections and tempo are byte-identical after every harmony edit.
- **SC-005**: 100% of panel controls have accessible names and are reachable by keyboard.

## Assumptions

- Chord timing edits use whole beats of the meter in force (finer timing is a non-goal here).
- Roman numerals are cleared when a symbol is edited (the existing MG-111 rule), and shown as unknown.
- Non-goals: automatic re-harmonisation, regenerating notes after a chord edit (the preview reports the authorized region only), drawing the lane inside the timeline view (the lead integrates views), docking.
