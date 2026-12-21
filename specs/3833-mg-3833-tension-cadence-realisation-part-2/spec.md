# Feature Specification: What the directions of a plan really change (MG-3833)

**Feature Branch**: `feat/g-engines-5`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-3833: "TENSION and CADENCE realisation, part 2: directors with no effect, ramp endpoints and tension apart from energy" (AC-3 to AC-8 of MG-2639 and the second half of its AC-2; extends the passed MG-673; source R8-366).

A **direction** is a statement of a plan that is meant to shape the notes: ENERGY, ENERGY ... TO, TENSION, VELOCITY, bar levels, ENDING,
DENSITY, VARIATION, PARAM, CC, FOLLOW, DEVELOPMENT, VOICING, CADENCE and ARRANGE ENERGY.

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default.

- Q: Do new warnings appear when a plan is compiled? → A: No. The report is asked for by its own command; the messages of compiling stay as they are.
- Q: Is `ENERGY 0.2 TO 0.9` one direction or two? → A: Two places: the start value (removed together with its ramp) and the ramp end (removed alone). The same holds for VELOCITY.
- Q: When does a heard chord count as the chord of the plan? → A: When it has the same root and one of the two chords holds all notes of the other (C and C7, D5 and Dm).
- Q: Do the new sound rules become the default? → A: No. They are chosen by number; another default is the owner's choice, because stored and seeded songs must not change.
- Q: Which report is given when a plan without a direction does not compile? → A: The direction is listed as "not measured" with the error; the report goes on.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See which directions change the song (Priority: P1)

A musician or an AI wrote a plan with many directions. They ask for a report. For each direction it says what it changed in the notes of
this song, or that it changed nothing and why, so that nobody relies on a line that does nothing.

**Why this priority**: today only known cases warn. A direction that is accepted, looks right and moves no note stays unnoticed.

**Independent Test**: ask for the report on plans with one working and one inert direction of each kind.

**Acceptance Scenarios**:

1. **Given** a plan with a direction that changes notes, **When** the report is made, **Then** the direction is listed with the number of changed notes and with what changed: starts, pitches, lengths, loudness, controllers.
2. **Given** a direction without which the song has the same notes, **When** the report is made, **Then** it is listed as having no effect with a warning that names the direction, also when compiling the plan gives no such warning.
3. **Given** a direction that changes something other than what it is meant for only (for example a VOICING that would change loudness), **When** the report is made, **Then** it is not counted as acting as intended.
4. **Given** any plan, **When** the report is made, **Then** the plan, the song and every compiled file stay as they are.

---

### User Story 2 - Confirm the end of a ramp and a cadence from the notes (Priority: P1)

A musician wrote `ENERGY 0.2 TO 0.9` and `CADENCE AUTHENTIC AT BAR 16`. They want to know that the last notes reach the energy, and that the
chords at bar 16 are really heard.

**Independent Test**: compare the reported ramp ends and chords with the ones read by the test from the compiled notes.

**Acceptance Scenarios**:

1. **Given** a section with an energy ramp, **When** the report is made, **Then** it gives the energy at the first and at the last note onset as measured from loudness, and the energy that the plan asks for at these two onsets; they agree within 0.05 when no later direction changes the loudness.
2. **Given** a cadence at bar 16, **When** the report is made, **Then** it names the two chords that sound there, read from the notes of all pitched tracks, or says "not realised".
3. **Given** a song whose notes at bar 16 were changed to another chord, **When** the cadence is read, **Then** the report does not repeat the chords of the plan.

---

### User Story 3 - Tension and energy apart (Priority: P2)

A musician wants a quiet, tense bridge: TENSION goes up, the loudness that ENERGY asks for stays. And a loud, calm ending.

**Why this priority**: today TENSION also makes notes louder or softer, so the two cannot be set apart.

**Independent Test**: compile the four combinations of low and high ENERGY and TENSION and read loudness and tension notes.

**Acceptance Scenarios**:

1. **Given** sound rules 3 and a section with ENERGY, **When** only TENSION changes, **Then** pitches or starts change and the loudness of the section stays.
2. **Given** a section with TENSION, **When** only ENERGY changes and no engine of the plan reads the energy, **Then** loudness changes and starts and pitches stay.
3. **Given** no choice of sound rules, **When** any plan is compiled, **Then** every note is the one of before.

### Edge Cases

- A plan that does not compile: the report gives the errors of the compile and nothing else.
- A plan that does not compile without one direction: that direction is listed as not measured, with the reason.
- A direction at its neutral value (ENERGY 0.5, TENSION 0.5): no effect, with the word "neutral". An engine that takes the energy as a parameter of its own, such as a drum engine, can have another default; there ENERGY 0.5 changes notes and is reported as an effect.
- A direction that is already named by a warning of the compile: the report repeats that warning's reason instead of a second one.
- A song without pitched notes at the cadence: not realised.
- Notes that form no known chord: the notes are listed by name and the cadence is not confirmed.
- A ramp in a section without notes: no measured ends; the direction has no effect.
- A ramp whose loudness is changed again by VELOCITY, bar levels or ENDING: the measured ends are given as they are and may differ from the plan.
- Drums do not count for the chords of a cadence.
- A section without ENERGY: sound rules 3 change nothing there.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The report MUST list every direction of the plan once, in the order of the plan's text groups (sections, harmonies, themes, tracks), with its place and wording.
- **FR-002**: The effect of a direction MUST be measured by comparing the notes and controllers of the song with those of the same plan without that one direction, same seed.
- **FR-003**: A direction whose removal changes nothing MUST be reported as a warning with the existing code for directions without effect and MUST name the direction and the reason if one is known.
- **FR-004**: For each kind of direction the report MUST know what it is meant to change and MUST say whether that changed.
  | Direction | Meant to change |
  |---|---|
  | ENERGY, its ramp end, VELOCITY, its ramp end | loudness |
  | bar levels | loudness, starts or lengths |
  | TENSION | starts, pitches or loudness |
  | ENDING | starts, lengths or loudness |
  | DENSITY | starts or lengths |
  | VARIATION | pitches or loudness |
  | CC | controllers |
  | FOLLOW, VOICING | pitches |
  | CADENCE | pitches or lengths |
  | DEVELOPMENT | starts, pitches or lengths |
  | ARRANGE ENERGY | starts |
  | PARAM | anything |

- **FR-005**: For a ramp the report MUST give measured and planned energy at the first and last onset.
- **FR-006**: For each cadence point the report MUST name the chords read from the notes, state whether each is the chord of the plan (same root, and one of the two holds all notes of the other), and say "not realised" when the arrival chord is not heard.
- **FR-007**: With sound rules 3, TENSION MUST leave the loudness alone in a section that has an ENERGY. Everything else MUST be as under rules 2, and rules 2 MUST stay the default.
- **FR-008**: A song in which rules 3 changed a note MUST carry the mark "3", and repeating a stored song MUST use the rules of its mark.
- **FR-009**: The report MUST be available as a command for a plan, as text and as data. It MUST NOT change files, use the network or change any output of compiling.

### Key Entities

- **Direction effect**: place in the plan, wording, kind, changed notes, what changed, acts as intended, reason when it has no effect.
- **Heard cadence**: bar, type, planned chords, heard chords, confirmed or not.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the test plans every kind of direction is found once acting and once inert, 100% told apart correctly.
- **SC-002**: Measured ramp ends differ from the planned energy by at most 0.05 on the test plans.
- **SC-003**: On the test plans all four cadence types at bar 16 are confirmed from the notes, and a song with changed chords there is not.
- **SC-004**: In the four combinations of ENERGY and TENSION, the mean velocity of the section's notes differs by less than 2% when only TENSION changes (rules 3), and no start or pitch differs when only ENERGY changes.
- **SC-005**: 0 changed files among the existing recorded songs.

## Assumptions

- The report is asked for; compiling does not make it, because it compiles the plan once per direction.
- "Energy" is loudness here. How often drums play is a matter of the engine, which may read the section's energy itself.
- Statements that write notes themselves (HARMONY chords, THEME notes, ANCHOR, ENGINE) or choose the sound (PROGRAM, CHANNEL) are not directions. MUTE and SECTIONS say who plays.
- Statistics on listeners' ratings of tension belong to research entry E03 and are out of scope.
