# Feature Specification: MG-498 Before/after note diff

**Feature Branch**: `498-mg-498-before-after-note-diff`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-498 Before/after note diff: Overlay additions, removals and changed notes with clear labels. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Independent exact-note comparison fixture. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-497 (candidate browser, which offers the candidate to compare). The
read-only proposal overlay of the layered roll (MG-427) already draws added, removed and changed notes of a candidate
song over a base song with pattern, outline and badge cues; stored candidates (MG-363) hold the exact candidate version
and its base version. What is missing is the bridge from a stored candidate to that overlay, and labels that say exactly
what changed for each note (which fields, before and after) in plain words. This feature owns no data: it reads the
stored candidate, its base version (or a second candidate of the same base) and computes the comparison; nothing is
written and no provider is contacted.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: Which version is drawn in the roll? → A: The "before" side (the candidate's base, or the first candidate); the after side's changes are the overlay. Added notes exist only in the overlay and in the list.
- Q: Which note properties count as a change? → A: Track, start, pitch, length (duration) and velocity, the same fields the roll overlay compares; articulation and motif tags are not compared here (the version diff MG-383 reports them).
- Q: How are positions written? → A: 1-based bar and beat from the side's own meter map plus the exact tick, e.g. "bar 3 beat 2 (tick 4320)"; pitches as names (A2, Bb2) with the MIDI number kept in the note data.
- Q: What makes the fixture "independent"? → A: The expected change list (kind, note ID, fields, bar, beat, cue, label) is written out literally in the test; for candidate pairs the test computes counts with its own ID-keyed comparison rather than the code under test.
- Q: What happens to an unknown or damaged candidate? → A: The comparison fails with the candidate store's error code and message; the panel says it could not be computed and that nothing changed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See exactly what a candidate changes (Priority: P1)

The musician picks a stored candidate and sees its base version in a read-only roll with the candidate's changes drawn
over it, plus a list with one row per changed note: "Added", "Removed" or "Changed: pitch, velocity", with track, bar
and beat, pitch name, length and velocity, and for a changed note each field as before -> after.

**Why this priority**: The core of comparing candidates.

**Independent Test**: An independent fixture: two hand-written songs whose differences are listed literally in the test
(kind, note, exact fields, bar and beat, cue, label); the computed comparison must equal that list exactly.

**Acceptance Scenarios**:

1. **Given** a base song and an edited copy with one added note, one removed note, a pitch and velocity change, a start
   move across a meter change, a note moved to another track and a length change on a locked note, **When** compared,
   **Then** exactly six changes are listed in time order with the expected labels, and three untouched notes are
   counted as unchanged.
2. **Given** a stored candidate, **When** compared with its base, **Then** the counts equal the counts the candidate
   record stored when it was created.
3. **Given** two stored candidates of the same base, **When** compared, **Then** the first is "before" and the second
   "after"; candidates of different bases are refused.

---

### User Story 2 - Read the differences without relying on colour (Priority: P1)

Each change has a symbol cue (+ added, x removed, ~ changed, L locked) and a text label; a legend explains the drawing
patterns in words; the list is reachable by keyboard and moving through it selects the changed note in the roll where
the note exists in the shown version.

### User Story 3 - Nothing changes by looking (Priority: P1)

Viewing a comparison never edits the song, the candidate or the workspace; the roll offers no edit path.

### Edge Cases

- Identical songs: "0 added, 0 removed, 0 changed, N unchanged" and an empty list.
- A note outside the playable range in either song: the comparison is refused with a clear error, never silently
  shortened.
- A note that keeps its ID but moves to another track is one change ("Changed: track"), not a removal plus an addition.
- A locked note's change carries "(locked: cannot be applied)".
- A missing or damaged candidate: an error naming the cause; nothing is shown as a comparison.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The comparison MUST match notes by stable note ID: present only after = added, only before = removed,
  present in both with any of track, start, pitch, length or velocity different = changed.
- **FR-002**: Each change MUST carry its kind, note ID, shown track name, 1-based bar and beat of its onset (after side;
  before side for removals), the before and/or after note, and for changed notes the exact changed fields in a fixed
  order (track, start, pitch, duration, velocity).
- **FR-003**: Each change MUST have a text label ("Added", "Removed", "Changed: <fields>"), a symbol cue (+, x, ~; "L"
  prefix when locked) and a full sentence with before -> after values.
- **FR-004**: The summary MUST state counts of added, removed, changed and unchanged notes, and locked changes when any.
- **FR-005**: The changes MUST be in the same order as the roll overlay draws them (time, track order, pitch, ID), so
  list and overlay agree.
- **FR-006**: A stored candidate MUST be comparable with its own base version, and with another stored candidate of the
  same base; different bases are refused (orch.diff.base).
- **FR-007**: The panel MUST show the overlay on a read-only roll, a legend in words, the summary and the list; keyboard
  movement through the list selects the shown note when it exists in the shown version.
- **FR-008**: Computing or showing a comparison MUST NOT write anything or contact a provider.

### Non-functional Requirements

- **NFR-001**: The comparison logic has no Qt or network dependency.
- **NFR-002**: The labels never rely on colour alone (symbol and words always present).

### Key Entities

- **Labelled note change**: kind, note ID, before/after note, changed fields, track, bar, beat, locked, cue, label, text.
- **Note diff**: labels of both sides, the overlay entries, the labelled changes and counts.

### Non-goals

- Side-by-side synchronized rolls (MG-499), audition (MG-500/501), metrics (MG-502).
- Comparing controllers, chords, sections or plans (the version diff MG-383 covers them).

## Success Criteria *(mandatory)*

- **SC-001**: The independent fixture's six expected changes and three unchanged notes match exactly (0 mismatches).
- **SC-002**: For stored candidates, counts equal the stored record counts; for a candidate pair, counts equal an
  independent ID-keyed comparison written in the test.
- **SC-003**: Viewing writes 0 events.
- **SC-004**: Every change row contains a symbol and a word label.

## Assumptions

- The base version is read from the candidate record's base revision; the shown roll draws the "before" song.
- Bar and beat come from each side's own meter map.
