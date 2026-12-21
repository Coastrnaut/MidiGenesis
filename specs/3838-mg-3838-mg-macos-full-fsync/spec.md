# Feature Specification: macOS durable flush asks the drive to empty its cache (MG-3838)

**Feature Branch**: `feat/g-album-runs`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-3838 (lead decision under decision 322, finding from the Mac run of batch I): "On macOS, flushFileDurably and
flushNaming in src/platform/platform_posix.cpp ask the drive to empty its write cache with fcntl(F_FULLFSYNC) and fall back to fsync when
that call is refused. Linux and Windows code paths and Windows outputs stay byte-identical. Only power loss is affected; crash and kill
behaviour is unchanged."

Terms used below:

- **Durable save**: the studio's atomic save: write a temporary file, flush it, put it in place of the old file, flush the folder.
- **Flush**: asking the system to put written bytes on the disk. On macOS the plain flush only hands the bytes to the drive, which may
  still hold them in its own cache; the **full flush** asks the drive to empty that cache as well.

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default.

- Q: Which answers of the full flush count as "refused"? → A: Any failure of the call; the plain flush then runs and decides the result
  (the plain flush keeps its own handling as before).
- Q: How is the "planted fsync-only build" made in a test that runs inside one build? → A: The flush routine takes the full-flush choice as
  an argument; the planted case calls it with the full flush switched off, exactly what an fsync-only build does, and the same check that
  passes for the real save must reject it.
- Q: Does the durable append (journal lines, written with the device-sync open flag) change too? → A: No. The ledger names the atomic
  save's flushes only; the append keeps its behaviour (a follow-up id can extend it).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A song saved on a Mac survives a power cut (Priority: P1)

A musician saves on a Mac. The power fails a moment after the save reports success. When the Mac starts again, the song is either the new
version or the old one, never lost, because the save asked the drive to empty its cache before it reported success.

**Why this priority**: the save promises that a reported save is on the disk; on macOS that promise needs the full flush.

**Independent Test**: on macOS, count the full flushes a durable save asks for: at least one for the file and one for its folder.

**Acceptance Scenarios**:

1. **Given** a Mac, **When** a durable save runs, **Then** it asks for a full flush of the saved file and of its folder before it reports
   success.
2. **Given** a file system on the Mac that refuses the full flush, **When** a durable save runs, **Then** it uses the plain flush instead
   and the save still succeeds when that one does; the refusal is counted.
3. **Given** a planted build whose durable save uses only the plain flush, **When** the test runs on macOS, **Then** the test fails.

---

### User Story 2 - Linux and Windows stay as they are (Priority: P1)

A musician on Linux or Windows sees no change: the same flushes, the same files, the same errors.

**Independent Test**: the existing atomic-save fault tests pass unchanged on all three platforms; on Linux the save uses the plain flush
only.

**Acceptance Scenarios**:

1. **Given** Linux, **When** a durable save runs, **Then** it uses the plain flush on the file and the folder and never the full flush.
2. **Given** Windows, **When** a durable save runs, **Then** the Windows code path and its outputs are byte-identical to before.
3. **Given** the existing atomic-save fault, kill and replace tests, **Then** they pass unchanged.

---

### User Story 3 - A write cut off by a size limit leaves the old file (Priority: P2)

A save is stopped half-way because the process may not write a file that large. The old file stays byte-identical and no partial file is
left.

**Independent Test**: on Linux and macOS, set a small file size limit, save a large song over a small one, and compare.

**Acceptance Scenarios**:

1. **Given** an existing file and a file size limit smaller than the new content, **When** a durable save runs, **Then** it fails, the
   existing file is byte-identical, and no temporary file is left in the folder.

### Edge Cases

- The full flush fails on one call and works on the next: each call decides for itself.
- The folder cannot be flushed at all (some file systems): the existing rule holds (the save reports it as before).
- Windows has no file size limit of this kind: the cut-off test is skipped there and says so.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: On macOS, every flush of a durable save (the temporary file before it is put in place, `flushFileDurably`, and the folder in
  `flushNaming`) MUST first ask for a full flush.
- **FR-002**: When the full flush is refused, the same flush MUST fall back to the plain flush, and its result decides success as before.
- **FR-003**: The platform layer MUST count full flushes asked for, full flushes refused and plain flushes done, so a test can read them;
  counting changes no behaviour and no output.
- **FR-004**: On Linux the flushes MUST stay plain flushes only; the full-flush counters stay 0.
- **FR-005**: On Windows the flush code path and every output MUST stay byte-identical; the counters read 0.
- **FR-006**: A test MUST fail on macOS when the durable save asks for no full flush on the file or on the folder (the planted fsync-only
  build), and the planted case MUST be part of the test so that its rejection is shown on every Mac run.
- **FR-007**: A cut-off write test MUST show, on Linux and macOS, that a save stopped by a file size limit fails, leaves the original
  byte-identical and leaves no partial or temporary file; on Windows it reports that it was skipped.
- **FR-008**: Crash and kill behaviour MUST stay as it is; the existing atomic-save fault and kill tests pass unchanged.
- **FR-009**: The durable append (journal lines) MUST keep its current behaviour on every platform.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On macOS one durable save asks for at least 2 full flushes (file and folder).
- **SC-002**: On Linux one durable save asks for 0 full flushes and at least 2 plain flushes.
- **SC-003**: The planted plain-only flush is rejected by the test in 100% of Mac runs.
- **SC-004**: The original file is byte-identical after the cut-off save, and the folder holds no new file.
- **SC-005**: Existing atomic-save fault tests: 0 changes, all pass on Windows, Linux and macOS.

## Assumptions

- This Windows machine cannot run macOS code; the macOS proof (SC-001, SC-003) needs the lead's Mac run on this branch's commit.
- The counters are process-wide and read by tests only.
- The ledger row of MG-3838 is on main (allocated by the lead); this branch does not edit the ledger.
