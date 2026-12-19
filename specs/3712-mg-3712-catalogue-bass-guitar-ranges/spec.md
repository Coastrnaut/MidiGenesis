# Feature Specification: Catalogue the General MIDI bass and guitar programs with realistic ranges (MG-3712)

**Feature Branch**: `feat/mg-3712-catalogue-ranges`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger row MG-3712, the lead's brief and research's conditions (2026-12-18). Music found that the range gate
falls back to role defaults for PROGRAM 34 (Electric Bass, picked, checked against synth_bass E1..G4) and PROGRAM 30
(Distortion Guitar, checked against nylon_guitar E2..B5). About 93 of 100 range faults in 31 funk titles come from this
fallback, not from musical faults.

## Clarifications

### Session 2026-12-18

- Q: Should the new entries also become choices for generation (program-swap mutations, orchestration of new parts, editor instrument names)? → A: No. They are range entries only: the range gate, the orchestration range review and instrument lookups by name or program use them; the lists that generation and the editor offer stay as they are, so no seeded generation output changes (conservative default; reversible).
- Q: What polyphony do the new entries get? → A: The family's existing value: 1 for every bass (as electric_bass), 6 for every guitar (as nylon_guitar and clean_guitar).
- Q: Which reading of "PROGRAM 34" is used? → A: MGL PROGRAM is the 0-based General MIDI number (0..127), as the existing entries show (electric_bass is 33, General MIDI 34 "Electric Bass (finger)"); so 34 is "Electric Bass (pick)" and 30 is "Distortion Guitar".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The gate checks a picked bass or a distortion guitar against its own range (Priority: P1)

A song has a bass track on PROGRAM 34 or a guitar track on PROGRAM 30. The range gate checks it against the range of
that instrument and names it, instead of another instrument's role-default range.

**Why this priority**: it is the whole ledger row; the false faults block titles for an artifact.

**Independent Test**: planted songs with notes just inside and just outside each new range; the gate passes the inside
note and fails the outside note, naming the new instrument and saying the range comes from the track's PROGRAM.

**Acceptance Scenarios**:

1. **Given** a bass track on PROGRAM 34 with a B0 (23) note, **When** the range gate runs, **Then** it passes.
2. **Given** the same track with an A#0 (22) note, **When** the gate runs, **Then** it fails and the message names
   `picked_bass`, its range B0..G4 (23..67) and "from PROGRAM 34".
3. **Given** a guitar track on PROGRAM 30 with an E6 (88) note, **When** the gate runs, **Then** it passes; F6 (89) fails
   naming `distortion_guitar` E2..E6 (40..88).

---

### User Story 2 - Every other General MIDI bass and guitar program has a range too (Priority: P1)

**Acceptance Scenarios**:

1. **Given** any program in the General MIDI guitar family (24..31) or bass family (32..39) on a track of the matching
   role, **When** the gate runs, **Then** the range used comes from that program (no role-default fallback), with notes
   at its low and high ends passing and one semitone beyond failing.

### User Story 3 - Nothing else moves without a listed reason (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the instruments catalogued before this change, **When** they are looked up, **Then** their names, programs
   and ranges are unchanged.
2. **Given** the scorer before this change (the Lakh stage 1 table's binary) and after it, **When** both score the same
   400 songs (200 Lakh files and the 200 funk parents), **Then** the metric tables are compared and the result (equal, or
   the list of changed metric ids with the reason) is recorded.

### Edge Cases

- A track whose role does not match the program's family (for example a Lead track on PROGRAM 30) keeps today's
  behaviour: the catalogue entry is per role and program.
- A song with a declared or inferred tuning or an opened synth bass keeps the tuning rule (MG-3538/3547), which comes
  first, unchanged: a drop tuning sets the bass range even on PROGRAM 34, whose own range now reaches lower (B0). Lead
  decision (reversible): the tuning rule is not changed here, because an `INSTRUMENT drop_d_bass` declaration has
  PROGRAM 34 as its sound and must keep its floor. Songs whose notes fit B0..G4 but get a drop tuning are a follow-up
  question for the tuning feature, not this one.
- Program numbers are 0-based (MGL PROGRAM 0..127); PROGRAM 34 is General MIDI program 35, "Electric Bass (pick)".
- The new entries are not new choices for program-swap mutations or new instrument names offered by the editor (see
  Clarifications). Tools that read a track's range by its PROGRAM (the register planner, MGL lint and register plan,
  the orchestration review) now use the program's own range for these 12 programs, which is the intent; a song using
  none of them is unaffected. An MGL `INSTRUMENT` naming a new entry (for example `picked_bass`) is now accepted.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every General MIDI guitar program (0-based 24..31) and bass program (32..39) MUST have a catalogued range
  for its role; the uncatalogued ones (25, 26, 28, 29, 30, 31, 32, 34, 35, 36, 37, 39) are added.
- **FR-002**: Every new range MUST come from a declared outside reference (the General MIDI 1 program list for the
  instrument identity, and the instrument's standard playable range: string count, tuning and fret count), cited in
  research.md. No range is tuned to any song or title.
- **FR-003**: PROGRAM 34 MUST read as a picked electric bass with a 5-string range B0..G4 (23..67); PROGRAM 30 as a
  24-fret electric guitar E2..E6 (40..88).
- **FR-004**: The range gate message MUST name the new instrument and say the range comes from the track's PROGRAM.
- **FR-005**: The instruments catalogued before this change MUST keep their names, programs and ranges.
- **FR-006**: The scorer equivalence check MUST be run: the metric tables of the Lakh stage 1 scorer and of this build
  on the same 400 songs, compared column by column; the committed result is "equal" or the list of changed metric ids
  with the reason. The songs and tables stay outside the repository.
- **FR-007**: Every fixture or golden hash that changes MUST be listed with its reason; none is expected. The MG-618 check uses PROGRAM 39 as its "uncatalogued bass program" example; 39 becomes catalogued, so that example moves to PROGRAM 87 (a deliberate test change, listed in tasks.md). Three MG-3538/3547 checks used PROGRAM 34 as "a standard 4-string
  bass" (lowest E1); with PROGRAM 34 now reaching B0, their untuned examples move to PROGRAM 33 (electric_bass, E1),
  which keeps their meaning: ai.song_layers, core.low_tuning_everywhere, core.opened_song. No golden or fixture hash changes.
- **FR-008**: The core stays Qt-free.
- **FR-009**: The new entries MUST NOT be added to the choices generation or the editor offer (program-swap mutations, instrument-name completion, arrangement instrument lists); they serve range checks and lookups only.
- **FR-010**: Each new bass entry has polyphony 1 and each new guitar entry 6.

### Key Entities

- **Catalogue entry**: name, role, General MIDI program, lowest and highest sounding pitch, polyphony.

## Success Criteria *(mandatory)*

- **SC-001**: For each of the 12 new programs, a note at each end of its range passes and a note one semitone beyond
  fails (48 planted checks).
- **SC-002**: The PROGRAM 34 and PROGRAM 30 gate messages name `picked_bass` and `distortion_guitar`.
- **SC-003**: 0 changes to the existing catalogue entries.
- **SC-004**: The equivalence result is recorded; the count of the 35 blocked funk titles that clear the range gate with
  the new catalogue is reported (a count only).

## Assumptions

- Standard instruments: 4-string bass E1 (28) to G4 (67) with 24 frets (the existing electric_bass entry); 5-string adds
  low B0; acoustic (upright) bass E1 to about G4; guitar in standard tuning from E2 (40), the high end set by the fret
  count (19 frets B5, 20 frets C6, 22 frets D6, 24 frets E6).
- This changes range-gate verdicts for songs using these programs; that is the purpose. Whether any registered metric
  moves is answered by FR-006.
