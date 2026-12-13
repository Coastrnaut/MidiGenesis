# Feature Specification: Songs of earlier runs stay, and the song index says where each came from

**Feature Branch**: `feat/b1000-album-checks`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-3154: that a run never overwrites or deletes the songs of earlier runs, and that the song index names arm, unit, seed and model, is promised
but not proven.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Which writers are meant? -> A: Three: the real-model tool, the experiment runner, and that runner's older Python version, which the first is compared with.
- Q: What counts as a file of the first run? -> A: Every file below its songs folder: songs, sources and the index.
- Q: May the second run add files to the first run's folder? -> A: No. The list of files must be the same too.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A new run leaves earlier songs alone (Priority: P1)

A person repeats an experiment. The songs of the first run must stay exactly as they were, because their checksums are already in records.

**Why this priority**: a paid song that is lost or changed can't be made again.

**Independent Test**: run twice into the same songs folder and compare every file of the first run before and after.

**Acceptance Scenarios**:

1. **Given** a finished run of the real-model tool, **When** the same command runs again, **Then** the second run has a folder of its own and every file of the
   first one, its index included, has the same bytes.
2. **Given** a finished run of the experiment runner, **When** it runs again within the same second, **Then** the second run's folder gets a number, and every
   file of the first one has the same bytes.

### User Story 2 - Two songs with one name are both kept (Priority: P1)

In one run, two different songs can have the same arm, unit and seed. Both must be kept.

**Why this priority**: the second song would silently replace the first.

**Independent Test**: keep two songs that differ in content under the same arm, unit and seed.

**Acceptance Scenarios**:

1. **Given** a kept song, **When** a different song with the same arm, unit and seed is kept, **Then** the first has its old bytes, the second gets a number
   in its name, and the index lists both, each with its own checksum.

### User Story 3 - The index says where a song came from (Priority: P2)

A person who opens the index wants to know which arm, unit, seed and model made a file.

**Why this priority**: without it a song can't be traced to its run.

**Independent Test**: read the named columns of each index row and compare them with what the run was told to do.

**Acceptance Scenarios**:

1. **Given** songs kept by both writers, **When** the index is read by column name, **Then** arm, unit, seed and model are the run's.
2. **Given** a song that no model made, **When** its row is read, **Then** the model is empty.

### Edge Cases

- Two songs with the same name and the same bytes: both are kept, as today.
- The model's name has characters that a file name can't hold: the index writes a hyphen for each, as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A test MUST run the real-model tool twice with its built-in stand-in for a model (no request leaves the computer), and compare every file of the
  first run's songs folder byte for byte before and after the second.
- **FR-002**: A test MUST do the same with both versions of the experiment runner, started with the same time.
- **FR-003**: A test MUST keep two different songs under one arm, unit and seed and check both files, their names and their index rows.
- **FR-004**: The tests MUST read the arm, unit, seed and model columns of the index by name, for a song with a model and for one without.
- **FR-005**: Existing checks MUST stay, and what the product writes MUST not change.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the first run's files are byte-identical after the second run, for all three writers.
- **SC-002**: Two songs with one name give two files and two index rows with different checksums.
- **SC-003**: Every index row has the expected value in all four columns.

## Assumptions

- The writers already behave this way; the feature adds the proof. A test that fails later shows a fault in the writer, not in this specification.
- Deleting by hand, or by a person's own cleaning, is out of scope.
- Songs in these tests come from development songs and the stand-in model.
