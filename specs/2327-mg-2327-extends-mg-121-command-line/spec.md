# Feature Specification: MG-2327 Documented exit examples asserted (extends MG-121)

**Feature Branch**: `feat/r7-g095-studio-cli`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Rule-8 addition to the passed MG-121 (the `midigenesis` command line). Source R8-054. Ledger asks: AC-1
attribute each diagnostic to the layer that produced it (test backlog.r8_054.ac01); AC-2 show studio actions that have no
headless route in the parity map (test backlog.r8_054.ac02); AC-3 hard-gate reasons, --weights, --all, sampled preview
(r8_covered R-IDEA-6316); AC-4 the documented example triggers for exit 4 and exit 6 are not asserted as exit codes
(research_a R-IDEA-6305).

## Clarifications

### Session 2026-12-22

- Q: Which failing batch item does the exit 6 example use? → A: An item with preset "nope" (unknown preset), beside one valid item, so `done=1 failed=1` (recommended: offline, fast, no audio).
- Q: Does the batch example write bundles into the output folder? → A: Yes for the valid item (MIDI and bundle without audio); the folder is under the test's build folder (recommended).
- Q: How is the table checked, by exact text or by key phrases? → A: Key phrases on the row of each code (`validate song.wav`, `midigenesis.batch`, `batch` item failed) (recommended: survives wording edits).

## Scope of this feature

| Ask | Status here |
|---|---|
| AC-4 documented exit 4 and exit 6 examples asserted | **Built here**: test `backlog.r8_054.ac04_documented_exit_examples` |
| AC-3 hard-gate reasons and related options | r8_covered (R-IDEA-6316): allocated to the covering item, not rebuilt here |
| AC-1 diagnostic producing layer | Proposed split (new id): every diagnostic code gains a `layer` (parser, validator, lint, analysis) and the CLI prints it; test backlog.r8_054.ac01 |
| AC-2 parity map of studio actions without a headless route | Proposed split (new id): the parity map lists each studio action with its CLI/MCP route or "no headless route"; test backlog.r8_054.ac02 |

AC-1 and AC-2 each change product output (diagnostic records, a generated map) and are each larger than this group's
remaining time; AC-4 stands alone.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Trust the troubleshooting table (Priority: P1)

A person reads the exit-code table in the troubleshooting guide and runs one of its examples; the exit code they see is
the one the table promises, and a change that breaks it is caught before release.

**Why this priority**: the table is the person's guide to errors; examples that were never asserted can drift.

**Independent Test**: run each example against the real `midigenesis` executable and compare its exit code with the table.

**Acceptance Scenarios**:

1. **Given** a file `song.wav` that is not a Standard MIDI File, **When** the person runs `midigenesis validate song.wav`,
   **Then** the exit code is 4 and the error names `midi.bad_header`.
2. **Given** a JSON file without `"schema": "midigenesis.batch"`, **When** the person runs `midigenesis batch FILE --dir D`,
   **Then** the exit code is 4 and nothing is written to D.
3. **Given** a valid batch config with one item that fails (an unknown preset) and one that succeeds, **When** the person
   runs it, **Then** the exit code is 6, stdout says `batch done=1 failed=1` and stderr has an `item '...' failed:` line.
4. **Given** the troubleshooting table, **When** the test reads it, **Then** the exit 4 row still names `validate song.wav`
   and the batch schema example, and the exit 6 row still names the failed batch item.

### Edge Cases

- A batch where every item fails still exits 6 (`done=0`).
- The `song.wav` file is made by the test (a few non-MIDI bytes); no audio is rendered or committed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A new test MUST run the three documented examples against the built `midigenesis` executable and assert
  exit codes 4, 4 and 6 with the stated messages.
- **FR-002**: The test MUST check that the troubleshooting table's exit 4 and exit 6 rows still name those examples, so a
  table edit and the assertions stay together.
- **FR-003**: No product behaviour, output or golden changes.
- **FR-004**: The spec MUST record AC-1 and AC-2 as a proposed split and AC-3 as covered elsewhere.

## Success Criteria *(mandatory)*

- **SC-001**: All three examples give the documented exit code in 100% of runs.
- **SC-002**: A planted change (a failed batch exiting 0) makes the test fail.

## Assumptions

- The executable is the one built by the Release preset; the test needs no network, provider or audio.
- Planted fault for the test: the batch failure exit forced to 0 (or the example removed from the table).
