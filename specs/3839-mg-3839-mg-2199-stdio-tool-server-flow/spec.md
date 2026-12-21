# Feature Specification: Song workspace tool server over stdio end to end (W7-106)

**Feature Branch**: `feat/g-flows-splits` (spec folder `specs/3839-mg-3839-mg-2199-stdio-tool-server-flow`)

**Created**: 2026-12-21

**Status**: Draft

**Ledger id**: MG-3839 (MG-2199 part 2; split by the lead under owner decision 322). Predecessor: MG-2199.

**Input**: User description: "The W7-106 row of tests/docs/user_flows/user-flows.tsv: the song-workspace stdio tool server is started, lists its tools, runs one read tool and one propose tool and exits cleanly, as an end-to-end CTest. AC-1: an end-to-end test starts the stdio server, runs a read and a propose tool, and checks the replies and a clean exit; a planted wrong reply and a planted hang are caught."

## Clarifications

### Session 2026-12-21

Autonomous run (lead brief): each question was resolved with the recommended default and recorded here.

- Q: Do the planted runs live in the same CTest as the real-server run, or in separate tests? → A: The same CTest
  `mcp.ws_stdio_flow`; one test function per mode, so one registered name covers the flow and its planted faults.
- Q: Is the test registered in the Qt-free core build? → A: No. It needs the Qt workspace store and the
  `midigenesis_ws_mcp` program, so it is registered only in Qt builds; the gate's core step never sees it.
- Q: What counts as a wrong `song.read` reply? → A: Any reply that is an error, lacks a `revision_token`, names a branch
  other than `main`, or reports a note count other than 4; an empty structured content fails on the missing token.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An MCP host drives the song workspace tool server end to end (Priority: P1)

A person connects an MCP host (for example Claude Code) to the song-workspace tool server program
`midigenesis_ws_mcp` started on their song workspace with the propose grant. The host starts the program, talks to it
one message at a time while its input stays open, asks which tools exist, reads the song with `song.read`, sends one
change with `song.propose`, and then ends the session by closing the program's input. The song on `main` must be
unchanged, the proposal must wait as a draft candidate for the person's approval in the studio, and the program must
exit cleanly.

**Why this priority**: This is the whole W7-106 flow; the audit found it untested end to end through the real program.

**Independent Test**: The CTest `mcp.ws_stdio_flow` starts the real program on a fresh workspace and checks every step.

**Acceptance Scenarios**:

1. **Given** a fresh song workspace holding one track of four unlocked notes, **When** the host sends `initialize`
   and waits for the reply, **Then** a reply with the same id arrives within the per-reply bound and names the server
   and a protocol version.
2. **Given** the initialized session, **When** the host sends `tools/list`, **Then** the reply lists `song.read` and
   `song.propose`.
3. **Given** the session, **When** the host calls `song.read` with the score included, **Then** the reply is not an
   error and carries a revision token, the branch `main` and a summary of 4 notes, plus the score text.
4. **Given** the read reply, **When** the host calls `song.propose` with that revision token and the score with the
   first note raised by 2 semitones, **Then** the reply is not an error and carries a candidate revision, a candidate
   hash of 64 hex digits, a candidate branch that is not `main`, and the base revision equal to the token read.
5. **Given** every reply has arrived, **When** the host closes the program's input, **Then** the program exits with
   code 0 within the exit bound and its output holds only the replies to the requests sent (no extra line).
6. **Given** the program has exited, **When** the workspace is reopened, **Then** `main` still has the token read in
   step 3 and the candidate revision exists on a draft branch authored by the assistant.

---

### User Story 2 - The checker catches a wrong reply and a hang (Priority: P1)

The same checker, run against a planted server that relays the real one but spoils one reply or never finishes, must
report a failure, so that the passing run means something.

**Why this priority**: AC-1 requires a planted wrong reply and a planted hang to be caught.

**Independent Test**: The same CTest runs the checker against the MG-968 stand-in server `mcp_buffering_standin`
in planted modes and expects each run to fail with a named reason.

**Acceptance Scenarios**:

1. **Given** the stand-in in `relay-empty=song.read` mode (the `song.read` reply has empty structured content),
   **When** the checker runs, **Then** it fails at the read step.
2. **Given** the stand-in in `relay-error=song.propose` mode, **When** the checker runs, **Then** it fails at the
   propose step.
3. **Given** the stand-in in `eof` mode (replies arrive only after input closes), **When** the checker runs, **Then**
   it fails at the first reply with a reply timeout, within the per-reply bound.
4. **Given** the stand-in in `relay-hang` mode (keeps running after input closes), **When** the checker runs,
   **Then** it fails at the exit step with an exit timeout, and the planted process is stopped.
5. **Given** the stand-in in `relay-noise` mode (one notification line after input closes), **When** the checker runs,
   **Then** it fails at the exit step with an extra stdout line.
6. **Given** the stand-in in `relay` mode (faithful relay), **When**
   the checker runs, **Then** it passes (the stand-in itself is not the cause of the planted failures).

### Edge Cases

- The program cannot be started (missing file or DLL): the checker fails at the start step with the error text.
- A reply line is not JSON or carries another id: the step fails with "bad reply".
- A notification line (no id) arrives on stdout: counted as an extra line and fails the clean-exit step.
- The planted hang never ends: the checker kills only the process it started, after the exit bound.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The test MUST start the real `midigenesis_ws_mcp` program with `--workspace <dir> --grant-propose` on a
  workspace it creates itself in a temporary folder, with a song of one track and four unlocked notes.
- **FR-002**: The test MUST send one request at a time and wait for the reply with the same id while the program's
  input stays open; the per-reply bound is 20 seconds.
- **FR-003**: The test MUST check the replies of `initialize`, `tools/list`, `song.read` and `song.propose` as in
  User Story 1, scenarios 1-4.
- **FR-004**: After closing the input, the test MUST require exit code 0 within 15 seconds (below the stand-in's 25-second planted hang) and no stdout line beyond the
  four replies.
- **FR-005**: After exit, the test MUST reopen the workspace and check that `main` is unchanged and the candidate is a
  draft revision authored by the assistant.
- **FR-006**: The same checker MUST be run against the stand-in in the modes `relay`, `relay-empty=song.read`,
  `relay-error=song.propose`, `eof`, `relay-hang` and `relay-noise`; it MUST pass on `relay` and fail on every planted mode at the
  step named in User Story 2.
- **FR-007**: The test MUST make no network connection and contact no provider; it runs with `QT_QPA_PLATFORM=offscreen`
  and a CTest timeout of 300 seconds.
- **FR-008**: The row W7-106 of `tests/docs/user_flows/user-flows.tsv` MUST become `covered` and name `mcp.ws_stdio_flow`,
  so `docs.user_flows` checks it is registered.
- **FR-009**: The test MUST stop only processes it started.

### Key Entities

- **Flow step**: one of start, initialize, tools/list, song.read, song.propose, exit, reopen; the checker reports the
  first failing step and its reason.
- **Planted mode**: a stand-in behaviour (`relay-empty=T`, `relay-error=T`, `eof`, `relay-hang`, `relay-noise`) with the step it must
  fail at.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the real program the flow passes all 7 steps, in under 60 seconds.
- **SC-002**: 5 of 5 planted modes are caught, each at its named step; the faithful relay passes.
- **SC-003**: The user-flows table shows W7-106 covered by a registered test (docs.user_flows passes).
- **SC-004**: 0 outbound connections and 0 provider calls during the test.

## Assumptions

- The stand-in `mcp_buffering_standin` (MG-968) in the `mg_core_tests` runner relays the real program given by
  `MG_MCP_STANDIN_REAL` with the same arguments; its modes are used unchanged.
- The test is a Qt (guiless) test program in the `mg_qt_tests` runner, since the workspace is a Qt SQLite store; it is
  registered only in Qt builds where `midigenesis_ws_mcp` exists.
- The test uses its own temporary folder, so it needs no RUN_SERIAL.
- The legacy `midigenesis_mcp` server and its tests are unchanged.
