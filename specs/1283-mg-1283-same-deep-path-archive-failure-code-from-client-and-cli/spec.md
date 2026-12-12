# Feature Specification: Same deep-path archive failure code from client and CLI

**Feature Branch**: `feat/mg-1246-1283-portability-export` (group G-G)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1283 (source group PG-60; G-R8-10 shard2 diagnosis, cand/g-r8-10-fix a9ca8b445). The same deep-path
archive failure gives the same code and message class from the client and the CLI. Nearest: MG-355 (pass); MG-662
envelope codes; MG-752 client/CLI parity; MG-1282 (up-front refusal, same group).

## Clarifications

### Session 2026-12-12

Autonomous run (lead standing rule): each question resolved with the recommended default.

- Q: How is "same depth" arranged when the client's scratch path is longer than a direct run's? → A: The planted project folder is padded per side so both sides' export target folders have the same absolute length (and both TEMP folders are equally deep), then each side runs the export once.
- Q: Which later-step failures are reclassified? → A: The backup snapshot write (createBackup) and the read-back extraction (inspectArchive) of an archive export, only when the failing path is at or over the 259-character limit on Windows; codes elsewhere are untouched.
- Q: Where does the parity test live? → A: Beside the MG-752 client tests (tests/r6/operator/client), as one new CTest `cli.r6_studio_client_archive_deep_path`, using the same Client driver and offline settings; Windows asserts the refusal on both sides, other platforms assert both sides succeed.

## Background

In gate G-R8-10 the same archive export from a deep folder failed in the studio client with `ws.store.permission`
("the backup snapshot could not be written") and in the direct CLI with `ws.archive.io` ("an extracted file cannot be
created"): both were the 260-character Windows path limit, reached at different steps because the two scratch paths
differ in length. Neither message said "path too long".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One code and one plain cause, whichever way the export is started (Priority: P1)

A person or an AI agent exports an archive from a deep folder, through the studio client (the scripted client that
drives the studio program) or the direct `midigenesis_ws studio export` command. Both report the same code,
`ws.archive.path_too_long`, the same exit class, and a message that names the path-length cause.

**Why this priority**: Agents and people decide what to do next from the code; a permission code sends them to check
file rights instead of shortening the path.

**Independent Test**: Plant one deep project (target folder and temporary folder past the limit) and run the archive
export once through the client and once directly, at the same path depth; compare code, exit and message class.

**Acceptance Scenarios**:

1. **Given** a planted deep project, **When** the export runs through the client and through the CLI, **Then** both
   give code `ws.archive.path_too_long` with the same exit code.
2. **Given** the same runs, **When** the messages are read, **Then** both say the path would be too long (character
   count and the 259-character limit) and neither uses permission or extraction wording.
3. **Given** a path-length failure that still happens at a later step (a file system that refuses a long path the
   up-front bound did not predict), **When** the backup snapshot or the read-back extraction fails and the failing path
   is at or over the limit, **Then** the code is also `ws.archive.path_too_long`, not `ws.store.permission` or
   `ws.archive.io`.

### Edge Cases

- A real permission failure on a short path keeps its own code (`ws.store.permission`); only failures whose path is at
  or over the limit are reclassified.
- On Linux and macOS no path-length reclassification happens (no such limit).
- The client adds no wording of its own: its envelope carries the program's code and message unchanged, so the parity
  normalisation (MG-752) compares them directly.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A path-length failure of the archive export MUST give `ws.archive.path_too_long` whether it is detected
  up front (MG-1282) or at the snapshot or read-back step.
- **FR-002**: The message MUST name the cause: the path length in characters, the 259-character limit and the folder.
- **FR-003**: The client and the CLI MUST report the same code and exit class for the planted deep project, shown by a
  test that runs both on the same planted project at the same depth.
- **FR-004**: Failures whose path is under the limit MUST keep their current codes.

### Key Entities

- **Planted deep project**: a test song workspace below a working folder long enough that the export's deepest path
  reaches the limit, with a temporary folder equally deep.

## Success Criteria *(mandatory)*

- **SC-001**: Client and CLI give 1 identical code and exit for the planted deep project (Windows).
- **SC-002**: 2 of 2 messages name the path-length cause; 0 use permission or extraction wording.
- **SC-003**: Existing short-path archive tests and the MG-752 client/CLI parity suite pass unchanged.

## Assumptions

- "Client" is the studio client of MG-752 (scripts/experiments/studio.py driving `midigenesis_ws studio`), which passes
  the program's envelope through; equal codes from the program therefore give equal codes from the client.
- The refusal parity runs on Windows, where the limit exists; on other platforms the test asserts that both sides export
  successfully at the same depth (Clarifications).
