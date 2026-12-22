# Feature Specification: Sections of an imported song are covered by the CAP-0220 section estimate

**Feature**: MG-1605 | **Created**: 2026-12-22 | **Status**: Draft
**Source**: CAP-0220 part 6, artifact song import (sections); acceptance AC-7 and AC-8, both merged into CAP-0220 AC-3. Nearest: MG-1602 (the
section and chord estimate, passed), MG-1107, MG-1102, MG-617, MG-876, MG-879.

## Background

The full review split CAP-0220 into parts. Part 6 kept two acceptance lines about the sections a musician gets when importing a song. The review
merged both into CAP-0220 AC-3 ("import sections and chord map") and gave them no separate acceptance. AC-3 is delivered by MG-1602, which passed,
with the test `backlog.cap_0220.ac03_import_sections_and_chord_map`. This feature checks that the merged lines are really held by that test, records
the coverage, and changes nothing in the product unless the check finds a gap.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (no owner question needed).

- Q: What do AC-7 and AC-8 require beyond AC-3? → A: Nothing; the ledger gives both the fail text "Same as AC3.", so they hold exactly when AC-3 holds
- Q: Where is the coverage recorded? → A: In this folder's coverage table (data-model.md); the ledger note is written by the lead at record time, never by this feature's agent
- Q: How is the planted fault applied? → A: As a local, uncommitted edit of the section estimate in mg_core, reverted before any commit

## User Scenarios & Testing

### User Story 1 - Sections from an import (Priority: P1)

A musician imports a MIDI file without markers and asks for the estimate. The song gets sections that cover all its bars; a file with markers keeps
its own sections.

**Why this priority**: it is the whole of the part.

**Independent Test**: run `backlog.cap_0220.ac03_import_sections_and_chord_map` and read which of its checks hold each merged line.

**Acceptance Scenarios**:

1. **Given** a file without markers made of parts A (8 bars), B (8 bars), A (8 bars), **When** it is imported with the estimate, **Then** the song
   has three sections starting at bars 1, 9 and 17, labelled A1, B1, A2.
2. **Given** a file with markers, **When** it is imported with the estimate, **Then** the sections are those of the markers.
3. **Given** any file imported without the estimate, **Then** the song has no estimated sections and is the same as before MG-1602.

### User Story 2 - Coverage on record (Priority: P2)

An engineer reading the ledger sees which test holds AC-7 and AC-8 and that a broken section estimate makes it fail.

**Independent Test**: plant a fault that merges the estimated sections into one; the test fails; remove the fault.

**Acceptance Scenarios**:

1. **Given** the planted fault, **When** the test runs, **Then** it fails; **When** the fault is removed, **Then** it passes.

### Edge Cases

- A song shorter than 16 bars of the same music gets one section (MG-1602 edge case; not re-tested here).
- The check finds a merged line that the test does not hold: the gap is reported as a finding for a new id (cycle-time rule 8), not fixed here.

## Requirements

### Functional Requirements

- **FR-001**: Each merged acceptance line (AC-7, AC-8) MUST be traced to the named checks of `backlog.cap_0220.ac03_import_sections_and_chord_map`
  that hold it.
- **FR-001a**: AC-7 and AC-8 MUST be treated as equal to AC-3 (ledger fail text "Same as AC3."); no new check is added for them.
- **FR-002**: A planted fault (a local, uncommitted edit, reverted before any commit) that breaks the section estimate MUST make that test fail, and the test MUST pass again once the fault is removed.
- **FR-003**: The feature MUST NOT change product code, stored formats, the test or any CMake file, unless FR-001 finds a gap; a gap goes to a new id.
- **FR-004**: Stored projects MUST open and replay unchanged; the import without the estimate MUST give the same song as before.

### Key Entities

- **Coverage record**: the merged line, the test name, and the checks that hold it.

## Success Criteria

- **SC-001**: 2 of 2 merged lines are traced to named checks.
- **SC-002**: The planted fault turns the test from pass to fail, and its removal turns it back.
- **SC-003**: The product diff of this feature is empty.

## Assumptions

- MG-1602's test is the one named by the ledger and is registered in tests/workspace_import.cmake.
- No provider, network or spend is involved; the test is offline.
