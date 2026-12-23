# Feature Specification: An interrupted export never leaves half a file (MG-3922)

**Feature Branch**: `feat/r7-g093-export`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-3922 is part c of MG-2119 (CAP-0502 AC-4): an interrupted export leaves either the old file or the complete new file,
never a partial one. Test `backlog.cap_0502.ac04_atomic_export`. The parts already written for this split (user story 3, FR-003,
SC-003, plan §c, tasks T005-T007) are in
[specs/2119-mg-2119-exported-midi-or-package-system-persist-part-2-of-2](../2119-mg-2119-exported-midi-or-package-system-persist-part-2-of-2/spec.md).

Context found in the code (2026-12-22): the MIDI, score (MusicXML) and package writers save through the atomic writer (a temporary
file beside the target, then a replace). The studio export has test-only fault switches that fail one save step as if the system
call had failed (MG-1282). The writer-level kill case is proven by `core.util_save_atomic_kill`. No test runs the studio's MIDI and
score exports over an existing file at each save step.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: How does the test tell the old file from the new one? → A: The old files come from the project's first version; a second version
  (one note fewer) is committed before the failing exports, so old and new bytes differ.
- Q: What counts as a temporary file left behind? → A: Any file in the export folder other than the export's own named outputs
  (song.mid or song.musicxml and the export manifest) after the export returns.
- Q: Is the backup step tested? → A: No: the export does not keep a backup, so the backup step is not on its path; the five points are
  create, write, flush, replace and the folder flush.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An interrupted export never leaves half a file (Priority: P1)

A person re-exports a song over last week's song.mid. The save fails part way (the disk fills, the machine stops). Afterwards
song.mid is either last week's file, byte for byte, or the complete new file; it is never cut short, and no temporary file is left
beside it.

**Why this priority**: a half-written file looks like a song and plays wrong; the person may not notice until much later.

**Independent Test**: the atomic export check runs a studio export of song.mid and of song.musicxml over existing files with the
save failing at each step, then once with no failure.

**Acceptance Scenarios**:

1. **Given** an existing song.mid and song.musicxml, **When** the export's save fails at create, write, flush or replace, **Then**
   the export reports the failure, each file keeps its old bytes, and the folder holds no temporary file.
2. **Given** the same files, **When** the save fails after the replace (the folder flush), **Then** the export warns that the folder was
   not flushed (`studio.io.folder_flush`), the target is the complete new file and no temporary file is left.
3. **Given** no failure, **When** the export runs, **Then** the new file is complete: song.mid equals the same version exported to an
   empty folder, and song.musicxml likewise.
4. **Given** a copy of song.mid cut to half its bytes (planted fault `partial-write`), **When** the check compares it with the old and
   the new file, **Then** the check refuses it.
5. **Given** the kill case (the process stops before the replace), **Then** the check's log names the writer-level test that proves
   it (`core.util_save_atomic_kill`), without killing a process itself.

### Edge Cases

- The target does not exist yet: a failed save leaves no file and no temporary file.
- The package export: its replace is covered by the existing bundle tests (MG-1041); this part names them in the log.
- An export path found that writes the target directly (not through the atomic writer) is moved onto it in this part.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a MIDI or score export fails at the create, write, flush or replace step, the target MUST keep its old bytes and
  no file other than the export's own named outputs MUST remain in the folder.
- **FR-002**: When the save fails after the replace, the target MUST be the complete new file.
- **FR-003**: Without a failure, the exported file MUST equal the same version exported to an empty folder.
- **FR-004**: A file cut short MUST fail the check (planted fault `partial-write`).
- **FR-005**: Every export write in the export and studio export code MUST go through the atomic writer; any that does not is moved
  onto it, or "none found" is recorded.
- **FR-006**: Exports that do not fail keep their bytes; the test runs offline with no provider call and no spend.

### Key Entities

- **Save step**: create, write, flush, replace and the folder flush after the replace; the fault switch fails one of them.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: At 5 of 5 fault points, for both formats, the old file is intact (create, write, flush, replace) or the new one is
  complete (folder flush).
- **SC-002**: 0 temporary files are left after any of the 10 failed exports (5 fault points x 2 formats).
- **SC-003**: The planted fault `partial-write` is refused (1 of 1).

## Assumptions

- The fault switches are test-only and no product host sets them (MG-1282).
- The kill case stays proven at the writer level; this test does not kill a process.
- The test runs in process on an in-memory project, as the MG-3524 export take check does.
