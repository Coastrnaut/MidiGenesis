# Feature Specification: The import checklist says what a recorded REAPER import showed

**Feature Branch**: `feat/b1000-io-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1391 (CAP-0101, R-IDEA-31307): the export checklist states what the recorded REAPER import observed (DAW,
version, date, checks seen) and keeps every other check pending. It claims no other DAW. A governance test compares that
text with the committed record summary.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: The full import report is not in the repository; what is "the committed record summary"? â†’ A: A new small file that holds only facts already
  published in the DAW compatibility guide, and names that guide as its source. Nothing is added from memory.
- Q: May the generated checklist change although exported bytes must not? â†’ A: Only its text, because the acceptance text asks for it. Song, stems and
  `stems.json` stay byte-identical (FR-007).
- Q: Does the record let the product tick a box for a new export? â†’ A: No. The record is about other files in an earlier file version. Every box stays
  empty (FR-003).
- Q: Is the failed Ableton Live attempt mentioned? â†’ A: Not in the exported checklist. It is no observation of an import; the guides already describe it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Know what has been seen and what has not (Priority: P1)

A musician opens the checklist of a fresh export and reads which program was once seen importing MidiGenesis files, when, in
which version and for which checks. The boxes for their own import stay empty.

**Why this priority**: the checklist now says only "pending", which hides a useful record; saying more than the record would be
worse.

**Independent Test**: export a small song and read its checklist.

**Acceptance Scenarios**:

1. **Given** any export, **When** its checklist is read, **Then** it names REAPER 7.86, the date 2026-12-01 and the checks
   the record lists, and says the files of that import were written in an earlier file version than this export.
2. **Given** the same checklist, **When** its boxes are read, **Then** every box is empty and the status of this export's own
   import is still pending.
3. **Given** the same checklist, **When** it is searched for other programs, **Then** no result is claimed for any of them.

### User Story 2 - Text and record cannot drift apart (Priority: P2)

A maintainer changes the record or the text, and an automatic check fails when the two no longer agree.

**Why this priority**: a claim about a DAW must never outlive or outgrow its record.

**Independent Test**: compare the text with the record, then with changed copies of the record.

**Acceptance Scenarios**:

1. **Given** the committed record summary, **When** the check runs, **Then** the checklist text and the summary agree on
   program, version, date, file version and every check.
2. **Given** a summary with another version, another date, one check more or one check less, **When** the check runs, **Then** it
   fails and names the field.

### Edge Cases

- The record holds checks that the checklist of one export has no line for (for example markers): they are named in the record
  paragraph only; no box is added.
- The export has lanes or articulation keys: their boxes stay empty even though the record lists those checks.
- A person ticks a box in their own copy: that is their own note. The product never reads the file back.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every exported checklist MUST state the recorded import: program, version, date, how it was made (an automated
  import, no person), the file version used then, and the list of checks that agreed.
- **FR-002**: The text MUST say that the record is about other files, not about this export, and that this export's own import
  is pending.
- **FR-003**: Every box MUST stay empty and the result line MUST stay pending.
- **FR-004**: The checklist MUST claim no result for any program that has no record. Ableton Live may appear only in
  instructions and key names.
- **FR-005**: One committed record summary MUST hold the program, version, date, file version, number of files and checks, and MUST
  name the document it was taken from.
- **FR-006**: An automatic check MUST fail when the checklist text and the summary differ in any of those fields.
- **FR-007**: The exported song, stems and `stems.json` MUST stay byte-identical; only the checklist text changes.

### Key Entities

- **Record summary**: the facts of one observed import (program, version, date, file version, file count, checks seen, source).
- **Import checklist**: the text file written into every export folder.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the facts in the checklist's record paragraph are found in the record summary, and the reverse.
- **SC-002**: 0 boxes are ticked and 0 programs other than REAPER are said to have been checked.
- **SC-003**: Each of four planted changes of the summary (version, date, a check added, a check removed) is detected.

## Assumptions

- The full report of the import is kept on the owner's machine and is not part of the repository. The committed facts are the
  ones already published in the DAW compatibility guide (REAPER 7.86, 2026-12-01, 41 files, imported twice); the summary is
  taken from there and adds nothing.
- No import is made for this feature, and nothing here says that the current file version was imported in a DAW.
- A new import adds a new summary by a later change; this feature does not choose between several records.
