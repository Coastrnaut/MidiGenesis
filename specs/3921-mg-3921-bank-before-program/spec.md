# Feature Specification: Bank select comes before the program (MG-3921)

**Feature Branch**: `feat/r7-g093-export`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-3921 is part b of MG-2119 (CAP-0502 AC-3): the MIDI export writes bank select MSB (controller 0), then LSB (controller
32), then the program change, and a round trip keeps that order and the detected role. Test
`backlog.cap_0502.ac03_bank_select_before_program`. The parts already written for this split (user story 2, FR-002, SC-002, plan §b,
tasks T008-T009) are in
[specs/2119-mg-2119-exported-midi-or-package-system-persist-part-2-of-2](../2119-mg-2119-exported-midi-or-package-system-persist-part-2-of-2/spec.md).

Context found in the code (2026-12-22): the current MIDI file version (V3) writes the tick-0 bank controls before the program, but
keeps the two bank controls in the order the song stores them. A song that stores the LSB before the MSB is written LSB first, and
many instruments then ignore or mis-apply the bank. This part's test finds that gap; the fix orders the MSB before the LSB.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: In scenario 1, which program does the file carry when the part's stored tick-0 program and the part's own program differ? → A: The
  fixture sets both to 49; when a tick-0 program is stored, the existing rule writes the stored one and not the part's own (unchanged
  by this part).
- Q: Which channel and kit does the drum part use? → A: The percussion channel (channel 10, index 9), kit program 25, bank MSB 0 and
  LSB 1, so its role comes from the channel.
- Q: How is the order read from the file? → A: From the written file's events at tick 0 on each part's channel, in file order, before
  any import, so the check does not depend on the importer.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Bank and program arrive in order (Priority: P1)

A person exports a song whose part uses a sound from a bank. The file selects the bank's MSB, then its LSB, then the program, so any
instrument picks the right sound. Reading the file back and exporting it again gives the same file and the same part role.

**Why this priority**: it is the only acceptance criterion of this part, and a wrong order picks the wrong sound.

**Independent Test**: the bank order round-trip check exports a song, reads the events at tick 0, imports the file and exports it
again.

**Acceptance Scenarios**:

1. **Given** a part with program 49 whose stored tick-0 controls are, in order, the program, LSB 2 and MSB 1, **When** it is exported,
   **Then** its channel's first events at tick 0 are MSB 1, LSB 2, then program 49.
2. **Given** a drum part on the percussion channel with a bank (MSB 0, LSB 1 stored in that order) and kit program 25, **When**
   exported, **Then** the same order holds on the drum channel.
3. **Given** the exported file, **When** it is imported and exported again, **Then** the two files are byte-identical and each
   imported part's role equals the role of the part that was exported (no role mark in the file; the role comes from the channel and
   program).
4. **Given** a copy of the exported events with the program moved before the bank (planted fault `program-first`), **When** the
   order check reads it, **Then** the check refuses it.

### Edge Cases

- A part with only an MSB, or only an LSB, at tick 0: the bank control comes first, then the program.
- Two MSB values at tick 0: they keep their stored order among themselves, before every LSB.
- A bank change after tick 0 is not moved.
- A part without a bank writes the same bytes as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: At tick 0 the MIDI export (V3) MUST write every MSB (controller 0), then every LSB (controller 32), then the program
  change, then the other tick-0 controls, for every part with a bank.
- **FR-002**: Reading the file back and exporting it again MUST give byte-identical output, and each imported part's role MUST equal
  the exported part's role.
- **FR-003**: A file with the program before the bank MUST fail the order check (planted fault `program-first`).
- **FR-004**: Files of parts without a tick-0 bank, files of parts whose stored bank already has the MSB first, and V1/V2 files MUST
  keep their bytes. Stored projects replay unchanged.
- **FR-005**: The test MUST run offline, with no provider call and no spend.

### Key Entities

- **Bank select**: the MSB (controller 0) and LSB (controller 32) values that, with the program, choose a sound.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In both fixture parts, the tick-0 order is MSB, LSB, program (2 of 2).
- **SC-002**: The re-export is byte-identical and both roles are kept (1 of 1 round trip).
- **SC-003**: The planted fault `program-first` is refused (1 of 1).

## Assumptions

- Only V3 output changes; V1 and V2 are kept for reproduction.
- The only bytes that change are those of songs that store the LSB before the MSB at tick 0; that is the defect being fixed.
- Role detection on import uses the existing rule (channel and program) when the file has no role mark.
