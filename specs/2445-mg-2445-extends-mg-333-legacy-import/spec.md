# Feature Specification: Clean refusal of very large imports (extends MG-333 Legacy import)

**Feature Branch**: `feat/r7-g029-song` (spec folder `specs/2445-mg-2445-extends-mg-333-legacy-import`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2445. Extends the passed MG-333 Legacy import. Rule-8 addition. Source R8-172 (RR16-0005). AC-1: importing a very large project is refused cleanly at the `ws import` output. Test backlog.r8_172.ac01; planted fault: MG-333 behaviour reverted to its passed state, so this ask fails. A clean refusal means one plain sentence naming the limit, no path, a stable error code, and nothing created."

## Clarifications

### Session 2026-12-22

- Q: Does the per-song limit apply to every import format, or only to project files? → A: Every format (project, MIDI, MGL plan, journal, song text); the check runs on the stored song, whatever the source.
- Q: Which exit code does a too-large refusal give at the command line? → A: The existing validation exit code (5), the same class as the blob store's own too-large refusal; no new exit code.
- Q: Does `ws reimport` (which shares the reader) change too? → A: It inherits the same refusal through the shared reader; only `ws import` is in the acceptance, so reimport is not tested separately here.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A project file over the size limit is refused cleanly (Priority: P1)

A person runs `ws import` on an old project file that is larger than a project file may be. Today (MG-333 as passed) the
import fails with the generic reader message ("file exceeds size limit") passed through as a read error, which does not
say what the limit is or that nothing was imported. With this feature the person gets one plain sentence that names the
limit and says nothing was imported, under its own stable error code, and no workspace folder is left behind.

**Why this priority**: It is the acceptance (AC-1) of the feature: the person learns why the import stopped and that
their disk is unchanged.

**Independent Test**: Import a project file just over the project limit into a new target; check the exit code, the
error code, the sentence, that no path appears in the output, and that the target does not exist afterwards.

**Acceptance Scenarios**:

1. **Given** a project file one byte over the project file limit, **When** the person runs `ws import <file> --into <new target>`,
   **Then** the command is refused with the too-large error code, the message names the limit in MiB and says nothing
   was imported, the message holds no directory path, and the target does not exist afterwards.
2. **Given** the same file, **When** the import is asked for machine-readable output, **Then** the error object carries
   the same code and sentence.
3. **Given** a project file at or under the limit, **When** it is imported, **Then** the import behaves exactly as under
   MG-333 (same revision, same score hash).

---

### User Story 2 - A song too large to store is refused before anything is written (Priority: P2)

A source of any supported format reads fine but the song it holds, once stored, would be larger than one stored song
may hold. Today the import would create the target workspace and fail only at the save. With this feature the import is
refused with the same too-large code and a sentence naming the per-song limit, before any target is created.

**Why this priority**: Same promise as story 1 (nothing created, plain sentence), for the second limit on the path.

**Independent Test**: Build a source whose stored song exceeds the per-song limit while the file stays under the project
file limit; import it; check the code, sentence and that the target does not exist.

**Acceptance Scenarios**:

1. **Given** a source whose stored song is over the per-song limit, **When** it is imported, **Then** it is refused with
   the too-large code, the sentence names the per-song limit in MiB, and the target does not exist afterwards.

### Edge Cases

- A file exactly at the project limit is accepted (the limit is inclusive); one byte over is refused.
- A `--journal` file given with an over-limit source is left unchanged, and no target is created for it.
- A missing source still gives the existing read refusal, not the too-large refusal.
- A non-empty target is still refused as before; the size check never touches the target.
- Stored workspaces and earlier imports replay unchanged: the feature only changes what happens when a limit is crossed.
- The refusal happens before any provider, network or spending path (there is none on this path).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `ws import` MUST refuse a project file larger than the project file limit with the error code
  `ws.import.too_large`.
- **FR-002**: `ws import` MUST refuse any source whose stored song would be larger than the per-song storage limit with
  the same error code, before a target workspace is created.
- **FR-003**: The refusal message MUST be one plain sentence that names the limit in MiB and states that nothing was
  imported; it MUST NOT contain a directory path.
- **FR-004**: After a too-large refusal the target MUST NOT exist (or, if it existed and was empty, MUST be unchanged).
- **FR-005**: Sources within both limits MUST import exactly as under MG-333 (same revision content and score hash).
- **FR-006**: The test `backlog.r8_172.ac01` MUST fail when the MG-333 passed behaviour (the generic read error) is
  restored.
- **FR-007**: The too-large refusal MUST end `ws import` with the existing validation exit code (5).

### Key Entities

- **Project file limit**: the largest project file the reader accepts (256 MiB).
- **Per-song limit**: the largest stored song one workspace revision may hold (64 MiB).
- **Too-large refusal**: error code `ws.import.too_large` plus one sentence.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of imports over either limit end with the too-large code and a path-free sentence naming the limit.
- **SC-002**: 0 target folders exist after a too-large refusal.
- **SC-003**: Imports under the limits are byte-identical to MG-333 imports (score hash equal) in 100% of the test cases.
- **SC-004**: The planted revert (generic read error restored) makes the acceptance test fail.

## Assumptions

- The limits themselves are not changed; only the refusal is made clean.
- The existing validation exit code (5) is reused; no new exit code is added.
- `ws reimport` shares the reader and inherits the refusal without a separate test.
- Only the file name and hash of a source are ever recorded (MG-333 rule), so no path can leak via records.
- No GUI change; the studio import path reuses the same reader and inherits the refusal.
