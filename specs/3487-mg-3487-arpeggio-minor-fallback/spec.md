# Feature Specification: Arpeggio without a chord follows the key's mode

**Feature Branch**: `feat/g-engines-3` (spec folder `specs/3487-mg-3487-arpeggio-minor-fallback`; first drafted on
`feat/mg-3453-3487-small`, 2026-12-18)

**Created**: 2026-12-18, revised 2026-12-20

**Status**: Draft

**Input**: MG-3487, follow-up of MG-1108: the arpeggio's fallback when no chord sounds uses a major third, also in a
minor key. AC-1: in a minor key with no chord the arpeggio uses the minor third; in a major key the output is
byte-identical to before. AC-2: changed goldens are listed with old value, new value and reason.

**Guard rail, lifted**: on 2026-12-18 the feature stopped at specify because a new arpeggio version changes the
catalogue digest recorded beside generated notes. On 2026-12-20 the lead approved the change as a reversible decision
(322): the digest is recorded, and no reader of songs compares it. Two conditions hold: a project or trace that
records arpeggio version 1 either replays byte for byte or says plainly that the version differs, and the pinned
factory sheets, the chart lock and the Music lane's files are not touched.

## Clarifications

### Session 2026-12-18

- Q: Which third is used in a minor key? → A: The key's mode decides. The minor modes (aeolian and its relatives that
  have a minor third over the tonic) take tonic+3. The major modes keep tonic+4. The fifth stays tonic+7.
- Q: What counts as "no chord"? → A: No chord event sounds at the step's tick (the same test used today).
- Q: Is the strategy version bumped? → A: Yes, every arpeggio strategy goes to version 2, following MG-653 and MG-1108.

### Session 2026-12-20

Autonomous run: each answer is the recommended reversible default.

- Q: What if the key's scale has both thirds, or neither? → A: With both the major third stays, with neither the major
  third stays too; only a scale that has the minor and not the major third changes. This is the smallest change.
- Q: How does a song saved before this change replay its old notes? → A: A newly built song whose arpeggio used the
  key's minor third carries a mark. Replaying a stored song without the mark uses the old rule.
- Q: What about a loose plan file, which carries no mark? → A: When it is compared with a recording and only the old
  rule gives the recorded notes, the replay reports a match and says that the old rule was used. A person can also ask
  for the old rule when compiling.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A minor-key arpeggio without chords sounds minor (Priority: P1)

A person, or a role, generates an arpeggio part for a song in a minor key where some bars carry no chord. The
arpeggio outlines the key's own triad, not a major triad on the tonic.

**Why this priority**: a major third over a minor tonic clashes with the key and is heard at once.

**Independent Test**: generate an arpeggio in A minor with no chords and read its pitch classes.

**Acceptance Scenarios**:

1. **Given** a song in A minor with no chords, **When** an arpeggio is generated with any pattern, **Then** its notes
   use only the pitch classes A, C and E.
2. **Given** a song in C major with no chords, **When** an arpeggio is generated, **Then** its notes are identical to
   the output before the change.
3. **Given** a minor-key song whose bars all carry chords, **When** an arpeggio is generated, **Then** the output is
   unchanged (the chord decides, as before).

### User Story 2 - A song saved earlier keeps its notes (Priority: P1)

A person replays a song that was saved before this change. The replay gives the notes they saved, or tells them that
the arpeggio version differs. It never gives different notes silently.

**Why this priority**: a saved song is the person's work; the lead made this a condition of the change.

**Independent Test**: build a minor-key song without chords under the old rule, store it without the mark, replay it,
and compare the files.

**Acceptance Scenarios**:

1. **Given** a stored song without the mark whose arpeggio has no chords in a minor key, **When** it is replayed,
   **Then** its notes are identical to the stored notes.
2. **Given** a song built after the change, **When** it is stored and replayed, **Then** its notes are identical too.
3. **Given** a plan file and a recording made under the old rule, **When** they are compared, **Then** the replay
   reports a match and names the old rule.
4. **Given** a promoted lab preset that records arpeggio version 1, **When** it is verified, **Then** it is refused
   with a message that names the version now in use.

### Edge Cases

- A song mixing chorded and chordless bars in a minor key: only the chordless steps change.
- A scale with both thirds (chromatic) or neither (suspended pentatonic): the output is unchanged.
- An arpeggio that writes a section as the fallback for another engine follows the same rule.
- A recording that matches neither rule is reported as not reproduced, under the current rule.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When no chord sounds at an arpeggio step, the arpeggio MUST use the tonic, the third and the fifth, where
  the third is minor if the key's scale has a minor and no major third over the tonic, and major otherwise.
- **FR-002**: Output in major-mode keys, and every step with a sounding chord, MUST stay byte-identical.
- **FR-003**: Every changed golden or fixture MUST be listed with its old value, new value and reason (tasks.md).
- **FR-004**: Every arpeggio strategy MUST carry version 2.
- **FR-005**: A song built from a plan MUST carry the mark exactly when the new rule could have changed its notes, so
  every other song keeps its bytes.
- **FR-006**: Replaying a stored song without the mark MUST use the old rule; with the mark, the new rule.
- **FR-007**: Replaying a plan file against a recording MUST try the old rule when the new rule does not match, and
  MUST name the old rule in the result and in a warning when it was used.
- **FR-008**: Compiling a plan MUST offer the old rule as an explicit choice; an unknown value is refused as a usage
  error that names the allowed values.
- **FR-009**: Pinned factory sheets, the chart lock and the Music lane's files MUST NOT change.

### Key Entities

- **Arpeggio strategy**: a catalogue strategy named after its pattern, with a version recorded wherever its output is
  declared.
- **Sound rules**: 1 (before this change) or 2 (now); the mark of a song records 2.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In A minor with no chords, 100% of arpeggio notes are A, C or E, for all eight patterns.
- **SC-002**: In C major with no chords, the notes of all eight patterns equal the notes of the old rule.
- **SC-003**: The list of changed goldens is complete: every difference in the targeted tests is on it.
- **SC-004**: A planted song made under the old rule replays with 0 different notes.

## Assumptions

- The key's mode is available wherever the arpeggio runs.
- Songs made from a preset always carry chords, so this change does not reach them.
- The mark and the two rules are shared with later changes of the same kind (MG-2796 uses them for themes).

## Dependencies

- MG-1108 (the same fix for the ambient swell), MG-670 (replay of a plan), MG-1539 (switches stored with a song).
