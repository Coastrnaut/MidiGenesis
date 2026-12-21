# Feature Specification: A theme that does not fit the harmony loop follows the chords in its repeats

**Feature Branch**: `feat/g-engines-3`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-2796 (extends MG-621): "AC-1: THEMEs loop blindly against the harmony {source
docs/lab/pipeline-map.md:75}" (gap 4 of that page; its line 28 today). Test `backlog.r8_523.ac01`.

## Clarifications

### Session 2026-12-20

Autonomous run: the answers are reversible defaults, not owner approvals.

- Q: When does a theme loop blindly? → A: When neither the theme nor the harmony loop is a whole multiple of the other,
  so each repeat of the theme starts over another chord. This is the test of the warning `mgl.compile.theme_loop`.
- Q: Which notes change? → A: Only the second and later statements in a section, and there only a note on a strong beat
  that is not in the sounding chord: it moves to the nearest chord note, as `FOLLOW HARMONY` does. The first statement
  stays exactly as written.
- Q: Is this the default? → A: Yes, under sound rules 2 (MG-3487), which is the default. `--sound-rules 1` gives the
  notes of earlier builds. MG-621's rule that engines are not flipped to chord snapping by default is untouched: this
  concerns written themes only.
- Q: What happens to a song saved earlier? → A: It has no sound-rules mark and replays with its own notes (MG-3487).
- Q: What about a track with `FOLLOW HARMONY`? → A: Unchanged; it already follows the chords in every statement.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Repeats of a theme agree with the chords (Priority: P1)

A musician writes a three-bar theme over a four-bar chord loop. The first statement sounds as written. The repeats fall
on other chords, and their strong beats now sit on chord notes.

**Why this priority**: It is the acceptance text.

**Independent Test**: Compile the plan and compare each strong beat of the repeats with the sounding chord.

**Acceptance Scenarios**:

1. **Given** a three-bar theme over a four-bar harmony loop in a twelve-bar section, **When** it is compiled, **Then**
   the first statement equals the written theme and every strong-beat note of the later statements is a chord note.
2. **Given** the same plan, **When** it is compiled, **Then** the rhythm, note lengths, dynamics and the number of notes
   equal those of sound rules 1.
3. **Given** the same plan, **When** it is compiled, **Then** one note says which track and section changed, and why.

---

### User Story 2 - Everything else keeps its notes (Priority: P1)

A theme that fits its loop, a track that follows the harmony, a drum track and a song saved earlier do not change.

**Why this priority**: Written notes are the musician's own; only the blind case may change.

**Independent Test**: Compile such plans under both rules and compare the bytes.

**Acceptance Scenarios**:

1. **Given** a four-bar theme over a four-bar loop, **When** compiled under both rules, **Then** the songs are identical
   and carry no mark.
2. **Given** a drum track or a track with `FOLLOW HARMONY`, **When** compiled under both rules, **Then** its notes are
   identical.
3. **Given** a stored song made under sound rules 1, **When** it is replayed, **Then** it has 0 different notes and the
   result says that sound rules 1 were used.

### Edge Cases

- No harmony in the section: nothing changes.
- The section ends before the second statement: nothing changes.
- A repeat whose strong beats already are chord notes: nothing changes and no mark is set.
- `DEVELOPMENT` and `KEY_CHANGE FOLLOW` are applied first; the chord step comes last, as for `FOLLOW HARMONY`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Under sound rules 2, in a cell whose theme or phrase does not fit the harmony loop of its section, every
  strong-beat note of the second and later statements MUST be a note of the sounding chord.
- **FR-002**: The first statement in each section MUST stay as written.
- **FR-003**: Only pitches MUST change; starts, lengths, velocities and motif ids stay.
- **FR-004**: Themes that fit their loop, tracks with `FOLLOW HARMONY`, drum and percussion tracks and compiles under
  sound rules 1 MUST stay byte-identical to the build before this feature.
- **FR-005**: When a note changed, the song MUST carry the sound-rules mark and the compile MUST print one
  `mgl.compile.sound_rules` note for the track and section.
- **FR-006**: The plan lint MUST judge the same pitches as the compiler writes under sound rules 2.
- **FR-007**: The recorded use of the motif MUST say "repeats fitted to the harmony" for a changed statement.
- **FR-008**: Changed golden values MUST be listed with old value, new value and reason in `tasks.md`.

### Key Entities

- **Statement**: one pass of the theme inside a section.
- **Sound rules mark**: see MG-3487.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted three-over-four plan 0 strong-beat notes of the repeats are outside the chord (under sound
  rules 1 at least one is).
- **SC-002**: 0 notes of the first statement differ from the written theme.
- **SC-003**: 0 notes differ in the control plans and in the replayed older song.

## Assumptions

- The warning `mgl.compile.theme_loop` stays: the drift is still worth knowing, and making the theme fit is still the
  better cure.
- No claim is made that the result sounds better; no listening was done.
- MG-621 and MG-620 are passed; their folders are not changed.
