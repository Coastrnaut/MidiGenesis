# Feature Specification: A second command reads the first command's exact persisted album (MG-2832, additions to MG-1111)

**Feature Branch**: `feat/r7-g144-album` (slot 1)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2832, rule-8 addition to the passed MG-1111 (auto album saves an album). AC-1: check that a
second command succeeds against the first command's exact persisted album and revision; the in-memory run loop and the
duplicates command exist."

The words used here: the **album token** is the stored album revision that `studio auto album` reports (`a<N>-<sha>`);
a **second command** is a later, separate `midigenesis_ws` process (`studio album duplicates`, `studio album check`,
`studio album export`); a **reopened project** is a copy of the project folder opened by a new process.

## Clarifications

### Session 2026-12-22

- Q: Where does the test take the album token from, the run's printed result or what is stored? → A: From the run's
  printed result (`result.album.revision`), which is what a person copies; the later commands then prove it is stored,
  because they run as new processes and on a copy of the folder.
- Q: Must the copy of the project be made while no command runs? → A: Yes; the copy is made after the first run has
  exited, so it holds only what was persisted.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The next command reads exactly what the run stored (Priority: P1)

A musician runs `studio auto album`, notes the album token it prints, and later runs `studio album duplicates --album
<token>` and `studio album check --album-revision <token>` as new commands. Both succeed and read that album revision, and they
name the same song version for each track as `studio album export` does.

**Why this priority**: AC-1, the handoff from the run to a later command through what is on disk.

**Independent Test**: CTest `cli.auto_album_persisted_handoff`.

**Acceptance Scenarios**:

1. **Given** a fresh project and the clean-4 album brief run offline, **When** `album duplicates --album T1` and `album
   check --album-revision T1` run, **Then** both exit 0 and name T1, and each track's song version equals the one `album export`
   names.
2. **Given** a copy of the project folder, **When** `album duplicates --album T1` runs on the copy, **Then** it exits 0 and
   its report is byte-identical to the one read from the original.

---

### User Story 2 - A later run does not move the first album (Priority: P1)

The musician runs `studio auto album` a second time. It stores a new album token T2. The first token T1 still reads the
first album: the duplicates report is byte-identical to before and each track's song version is unchanged; with no
`--album` option the commands read T2.

**Why this priority**: AC-1, "the first command's exact album and revision", not the newest one.

**Independent Test**: part of `cli.auto_album_persisted_handoff`.

**Acceptance Scenarios**:

1. **Given** a second run storing T2, **When** `album duplicates --album T1` runs, **Then** it names T1 and its report and
   per-track versions equal the first read.
2. **Given** the same project, **When** `album duplicates` runs with no `--album`, **Then** it names T2 and T2 differs from T1.

### Edge Cases

- An unknown album token is refused (exit 2) and names no album; the test asserts one such refusal.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The test MUST run every command as a separate process against the real studio binary, offline, with no
  provider and no spend.
- **FR-002**: It MUST assert that `album duplicates --album T1` and `album check --album-revision T1` exit 0, name T1 and name the
  same per-track song versions as `album export`.
- **FR-003**: It MUST assert that a copy of the project folder answers `album duplicates --album T1` with a byte-identical
  report.
- **FR-004**: It MUST assert that after a second run (token T2 != T1) `--album T1` still reads T1 with a byte-identical
  report and the same versions, and no option reads T2.
- **FR-005**: It MUST assert an unknown token is refused with exit 2.
- **FR-006**: No product code or existing golden changes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 later commands succeed on T1 and name the same 4 song versions as the export.
- **SC-002**: The duplicates report for T1 is byte-identical in 3 reads (original, copy, after the second run).
- **SC-003**: After the second run, no option names T2 and T2 != T1.

## Assumptions

- The album brief clean-4 and its offline run are MG-1111's (`tests/r6/autonomy/album/albums/clean-4.json`, seed 1, fixed
  clock, two iterations).
- "Report" means the `result.report` object of `album duplicates`, compared as its JSON text.
