# Feature Specification: Same deep-path archive failure code from client and CLI

**Feature Branch**: `feat/mg-1246-1283-portability-export` (group G-G)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1283 (source group PG-60; G-R8-10 shard2 diagnosis, cand/g-r8-10-fix a9ca8b445). The same deep-path
archive failure gives the same code and message class (a message that names the same cause) from the client and the
CLI. Nearest: MG-355 (pass); MG-662 answer codes; MG-752 client/CLI parity; MG-1282 (up-front refusal, same group).

## Clarifications

### Session 2026-12-12

Autonomous run (lead standing rule): each question resolved with the recommended default.

- Q: How is "same depth" arranged when the client's scratch path is longer than a direct run's? → A: The planted project folder is padded per side so both sides' export target folders have the same absolute length (and both TEMP folders are equally deep), then each side runs the export once.
- Q: Which later-step failures are reclassified? → A: None (revised at converge, T006). The up-front check of MG-1282 bounds every file the export writes (its FR-004), so a path-length failure cannot reach the backup snapshot or the read-back extraction step; both keep their own codes for every other cause.
- Q: Where does the parity test live? → A: Beside the MG-752 studio client tests (folder named in plan.md), as one new test `cli.studio_client_archive_deep_path`, using the same scripted client and offline settings; Windows asserts the refusal on both sides, other platforms assert both sides succeed.

### Session 2026-12-25

Checklist repair (requirements review of 2026-12-25, gate 6). The answers write down what is built at c4f3744e99; each is a
reversible lead decision (no one asked).

- Q: Must the client and the CLI give the same exit code, or only the same kind of exit? → A: The same exit code. As
  built, the test requires exit 7 (refused) and `ws.archive.path_too_long` on both sides on Windows, and the same exit on
  both sides elsewhere; FR-003 now says exit code, like scenario 1 and SC-001.
- Q: What is the "message class"? → A: A message that names the path-length cause: it gives the path length in characters
  and the 259-character limit, and speaks neither of permission nor of extraction (scenario 2, SC-002).
- Q: What does "every surface" in FR-001 cover? → A: Every way of starting the archive export, the direct command, the
  studio client and any other caller, because the code comes from the export's own up-front check that all of them share;
  the test checks the client and the CLI.
- Q: How are the code names said for a reader without programming? → A: The function names, the test folder, the client's
  script path and the words "envelope" and "parity normalisation" move to plan.md; the spec says "the client's answer" and
  "the parity comparison". No requirement changes.

## Background

In gate G-R8-10 the same archive export from a deep folder failed in the studio client with `ws.store.permission`
("the backup snapshot could not be written") and in the direct CLI with `ws.archive.io` ("an extracted file cannot be
created"): both were the 260-character Windows path limit, reached at different steps because the two scratch paths
differ in length. Neither message said "path too long".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One code and one plain cause, whichever way the export is started (Priority: P1)

A person or an AI agent exports an archive from a deep folder, through the studio client (the scripted client that
drives the studio program) or the direct `midigenesis_ws studio export` command. Both report the same code,
`ws.archive.path_too_long`, the same exit code, and a message that names the path-length cause.

**Why this priority**: Agents and people decide what to do next from the code; a permission code sends them to check
file rights instead of shortening the path.

**Independent Test**: Plant one deep project (target folder and temporary folder past the limit) and run the archive
export once through the client and once directly, at the same path depth; compare code, exit and message class.

**Acceptance Scenarios**:

1. **Given** a planted deep project, **When** the export runs through the client and through the CLI, **Then** both
   give code `ws.archive.path_too_long` with the same exit code.
2. **Given** the same runs, **When** the messages are read, **Then** both say the path would be too long (character
   count and the 259-character limit) and neither uses permission or extraction wording.
3. **Given** an export that passes the up-front check, **When** the backup snapshot or the read-back extraction fails
   for another cause, **Then** that step's own code is kept (`ws.store.permission`, `ws.archive.io`).

### Edge Cases

- A real permission failure on a short path keeps its own code (`ws.store.permission`); the new code is given only
  by the up-front check.
- On Linux and macOS the path-length code is never given (no such limit).
- The client adds no wording of its own: its answer carries the program's code and message unchanged, so the parity
  comparison (MG-752) compares them directly.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A path-length failure of the archive export MUST give `ws.archive.path_too_long` on every surface (every
  way of starting the export: the direct command, the studio client and any other caller), given by the up-front check
  of MG-1282 before any step that could fail with another code.
- **FR-002**: The message MUST name the cause: the path length in characters, the 259-character limit and the folder.
- **FR-003**: The client and the CLI MUST report the same code and exit code for the planted deep project, shown by a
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

- "Client" is the studio client of MG-752 (the experiments' scripted client driving `midigenesis_ws studio`; its file is
  named in plan.md), which passes the program's answer through; equal codes from the program therefore give equal codes from the client.
- The refusal parity runs on Windows, where the limit exists; on other platforms the test asserts that both sides export
  successfully at the same depth (Clarifications).
