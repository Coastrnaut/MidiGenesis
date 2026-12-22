# Feature Specification: MG-2215 Bounded standard-input request read (RS-014 residual)

**Feature Branch**: `feat/r7-g095-studio-cli`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-2215 RS-014 residual: `midigenesis_ws command <dir> --request -` and the `--request -` path of `studio` read standard input to end of input with no size or time bound before checking the 1 MiB request limit. AC-1: reading the request from standard input stops at the 1 MiB request limit and at a documented time limit, and refuses the request with a clear error instead of waiting to end of input. Test backlog.cap_0574.ac01_bound_stdin_request_read (planted fault: the command reads standard input to the end with no size or time bound before checking the limit). Oversize keeps ws.command.size (exit 4, nothing executed); a read that does not finish within the time limit is refused with a new stated code ws.command.timeout; file requests keep their bounded read; nothing is opened before the request is read and checked; goldens unchanged."

## Clarifications

### Session 2026-12-21

- Q: Can a person change the 30-second time limit for one run? → A: No; it is a fixed documented limit with no new option (recommended default, autonomous run).
- Q: Is a slow producer that keeps sending data but finishes after 30 seconds refused? → A: Yes; the limit covers the whole read from its start, not the gap between bytes (recommended default).
- Q: What happens to the bytes already read when a limit is hit? → A: They are discarded; nothing is parsed, executed or stored (recommended default).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An oversize piped request is refused at the limit (Priority: P1)

An automation script pipes a request document into `midigenesis_ws command <dir> --request -` or `studio --request -`. When the piped data grows past the 1 MiB request limit (for example a runaway producer that never stops writing), the command stops reading as soon as it has seen more than 1 MiB, refuses with the existing code `ws.command.size` (exit code 4) and runs nothing.

**Why this priority**: This is the size half of AC-1; today the command keeps reading until the producer closes the pipe, so a producer that never stops makes the command grow without limit.

**Independent Test**: Feed a standard input that delivers more than 1 MiB and then neither ends nor sends more. The command returns `ws.command.size` with exit 4; the song is unchanged. Planted fault: with the read reverted to "read to end of input", the run never returns and the test fails on its timeout.

**Acceptance Scenarios**:

1. **Given** a song workspace and a standard input that delivers 1 MiB + 1 byte and then stalls without end of input, **When** the person runs `midigenesis_ws command <dir> --request -`, **Then** the command returns within the time limit with error code `ws.command.size`, exit 4, and the workspace head and version count are unchanged.
2. **Given** the same stalled oversize input, **When** the person runs `studio --request - --input <song> --json`, **Then** the envelope reports `ws.command.size`, exit 4, and nothing is executed.
3. **Given** a request document of at most 1 MiB that ends normally, **When** it is piped in, **Then** the command runs exactly as before (existing outputs unchanged).

---

### User Story 2 - A stalled piped request is refused at a documented time limit (Priority: P1)

A script starts the command with `--request -` but its producer stalls without sending the whole document or closing the pipe. Instead of waiting forever, the command waits at most the documented time limit (30 seconds from the start of the read), then refuses with the new code `ws.command.timeout` (exit 4) and a message naming the limit, and runs nothing.

**Why this priority**: This is the time half of AC-1.

**Independent Test**: Feed a standard input that sends a partial document and then stalls. The command returns `ws.command.timeout` with exit 4 after about 30 seconds (and not before the limit); nothing was executed.

**Acceptance Scenarios**:

1. **Given** a standard input that sends `{"command":` and then stalls without end of input, **When** the person runs either command with `--request -`, **Then** after the 30-second limit the command refuses with `ws.command.timeout`, exit 4, the message names the 30-second limit and says nothing was executed, and the workspace is unchanged.
2. **Given** a request that ends normally within the limit, **When** it is piped in, **Then** no timeout is reported.

### Edge Cases

- Exactly 1 MiB of input followed by end of input is accepted (limit is inclusive), as today.
- When more than 1 MiB has arrived and the time limit passes at the same moment, the size refusal (`ws.command.size`) is reported.
- Input that ends after more than 1 MiB is refused with `ws.command.size` as today (same code, same exit).
- A read error on standard input before the limit is treated like end of input (the partial text is then parsed and refused as invalid JSON, as today).
- A request file (`--request <path>`) keeps its existing bounded read and codes; the time limit applies only to standard input.
- After a timeout the command still exits promptly even though the producer may keep the pipe open.
- A producer that keeps sending small pieces but has not finished after 30 seconds is refused with `ws.command.timeout`; the partial bytes are discarded.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Reading a request from standard input (`--request -`) MUST stop as soon as more than 1 MiB (1,048,576 bytes) has been read, without waiting for end of input, and the command MUST refuse with `ws.command.size` (exit 4) and execute nothing.
- **FR-002**: Reading a request from standard input MUST stop when the documented time limit of 30 seconds, measured from the start of the read, passes before end of input or the size limit; the command MUST refuse with the new error code `ws.command.timeout` (exit 4), a message that names the limit and states nothing was executed, and execute nothing.
- **FR-003**: Both routes that accept `--request -` MUST apply FR-001 and FR-002 identically: `midigenesis_ws command` and the `studio` command family (in both the workspace host and the Qt-free core host).
- **FR-004**: No workspace store, project lock or song file MUST be opened or changed before the request has been fully read and checked against both limits.
- **FR-005**: The new code `ws.command.timeout` MUST map to exit code 4 in the shared error-to-exit table, and MUST be listed in the CLI documentation together with the 30-second limit.
- **FR-006**: Request files (`--request <path>`), requests within both limits, and every existing golden output MUST behave exactly as before.
- **FR-007**: After a refusal for a time limit the process MUST end promptly (within the SC-002 window) even if the producer keeps standard input open.
- **FR-008**: The bytes read before a refusal MUST be discarded: never parsed, executed, stored, or written to output or logs.

### Key Entities

- **Request read limits**: the size limit (1 MiB, inclusive) and the time limit (30 seconds from the start of the read) that bound a standard-input request.
- **Refusal codes**: `ws.command.size` (existing) and `ws.command.timeout` (new), both exit 4, both with "nothing was executed".

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a standard input that delivers more than 1 MiB and then stalls, both commands refuse with `ws.command.size` in under 5 seconds (previously: never returned).
- **SC-002**: With a standard input that stalls before completing the request, both commands refuse with `ws.command.timeout` no earlier than 30 seconds and no later than 40 seconds after the read starts.
- **SC-003**: In 100% of refusals the workspace head and version count are unchanged.
- **SC-004**: Every existing golden and the existing request-size tests pass unchanged.

## Assumptions

- The documented time limit is a fixed 30 seconds (no new option); a well-behaved script writes a request of at most 1 MiB far faster than that. A longer or configurable limit can be a later feature.
- Exit code 4 ("parse") is reused for the timeout, as it is for the size refusal: in both cases the request could not be read as a complete document.
- The test name `backlog.cap_0574.ac01_bound_stdin_request_read` from the ledger is the acceptance test.
- Only standard input is in scope; request files already have a bounded read.
