# Feature Specification: One bounded child-process runner in the platform seam

**Feature Branch**: `round8/mg-1023-1027-errors-helpers`
**Created**: 2026-12-09
**Status**: Draft
**Input**: MG-1027 (Round 8, F08-5, group G6). Acceptance R8F08-AC04 (process result), round8-master-plan.md section 6;
planning note F08-shared-utilities.md §2.2 AC04, §3.3 Process, §6 AC04. Depends on MG-1023 (error registry).
WIN-tagged: implementation starts only after Sat Dec 12 23:59 EST, because it edits the evidence poller used by the
RC1 runs; specify..analyze now. Shared-file order S9 (tools/evidence/**): MG-1023, then MG-1027 (poll), then MG-1022.

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: What limits apply when a caller does not set them? → A: Time limit 120 s, output limit 16 MiB, error limit
  16 MiB. There is no "no limit" value; a caller that needs more sets a larger number explicitly.
- Q: Does the child get the caller's environment? → A: Yes, the caller's environment is inherited and the given entries
  are added or replace existing ones (same as the poller and the test harness do today).
- Q: How is standard input given? → A: Either as text or as a file path (the poller passes a file today); with
  neither, the child's standard input is empty and closed.
- Q: Is stopping the whole child tree on timeout a change for the poller? → A: Yes, an intended one: today only the
  direct child is stopped on a timed-out one-shot run; afterwards its descendants are stopped too. Recorded fields do
  not change (timeout still records a null exit code).
- Q: Which outcome is reported when the child exits normally but one stream passed its limit? → A: `output_cap`, with
  the exit code reported and `truncated` true; `exited` is reported only when nothing was discarded.

### Session 2026-12-10 (implement findings, lead's go 2026-12-10 for branch-only work; reversible lead decisions)

- Q: The WIN tag held implementation until after Sat Dec 12 23:59 EST. → A: the lead assigned the feature on
  2026-12-10; the work lives only on a round8/* branch (no merge into main, no gate), so the RC1 runs keep their
  frozen binaries and sources untouched; the WIN reason (RC1 sources) is met by the branch boundary.
- Q: What does the runner do with descendants left after a normal exit? → A: they are stopped too when the run ends
  (Windows: the job is ended, which KILL_ON_JOB_CLOSE would do at the handle close anyway; POSIX: the group is killed
  while the exited child is still unreaped, so its group id cannot be reused), so a leftover never holds the pipes
  open past the deadline. A caller that needs a lasting background process starts it another way.
- Q: The poller records a Windows loader failure (0xC0000142 / 0xC000012D with no output) as the raw unsigned exit
  code today. → A: runBounded reports it as `start_failed` (spec edge case) and keeps `exitCode` set to the system's
  code, so the poller records the same number as before (records unchanged, FR-007).
- Q: How does the timeout test prove the tree is gone without OS calls in the test? → A: the child and the grandchild
  each append one byte every 100 ms to their own heartbeat file; after the run returns, neither file grows over the
  next 1.5 s, and both had grown before (so both ran). The time limit is 5 s (generous; the spec's 2 s was an example).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A child process can never hang the caller or exhaust its memory (Priority: P1)

A tool that runs another program (a query, a studio call, a version-control command) needs every run to end in one
clearly named outcome: the child exited (with its code), the time limit passed (the whole child tree was stopped), the
child could not be started, or its output passed the size limit (the rest was discarded, nothing grew without bound).
Today the product's command runner has no time limit and no output limit, and the bounded runners that exist are in
the test harness (which must stay independent) and in the repository checker.

**Why this priority**: R8F08-AC04: "typed status separates exit, timeout, parse and resource cap; no swallowed error,
no unbounded allocation".

**Independent Test**: A small test child program is run in four modes (exit with code 3; sleep past the limit; print
text that is not valid JSON; write 64 MiB to its error stream) and each run gives the expected outcome.

**Acceptance Scenarios**:

1. **Given** a child that prints "x" and exits with code 3, **When** it is run with a 30 s limit, **Then** the outcome is
   `exited`, the code is 3, the output is "x" and nothing is marked truncated.
2. **Given** a child that starts its own grandchild and sleeps 120 s, **When** it is run with a 2 s limit, **Then** the
   outcome is `timeout`, no exit code is reported, and neither the child nor the grandchild is still running afterwards.
3. **Given** a child that prints `{"a":` and exits 0, **When** its output is read as JSON through the runner's JSON
   form, **Then** the run outcome is `exited` with code 0 and the JSON step reports the parser's own failure code
   (`json.truncated` for this input; any `json.*` code in general), distinct from every run outcome.
4. **Given** a child that writes 64 MiB to its error stream with a 1 MiB error limit, **When** it is run, **Then** the
   outcome is `output_cap`, the error text kept is exactly 1 MiB, `truncated` is true, the child's exit code is still
   reported, and the caller's memory for that run stays near the limits rather than the 64 MiB written.
5. **Given** a program path that does not exist, **When** it is run, **Then** the outcome is `start_failed` with a
   message naming the program, and no exception escapes.

---

### User Story 2 - The evidence poller's one-shot runs use the shared runner (Priority: P2, after the paid window)

The evidence poller runs a few programs one-shot (a port query with a time limit; the command under test on platforms
without connection tables; the plain exec mode) through a private child class borrowed from the repository checker. A
maintainer needs these one-shot runs on the shared runner with the poller's recorded outputs unchanged. The watched
run (the poller observes the running child's process id and connections) keeps its current class, because it needs the
running child, not just the result.

**Why this priority**: removes the poller's dependence on checker internals for batch runs; scheduled after the RC1
runs (WIN tag).

**Independent Test**: The poller's existing tests (exec mode, bound query, non-Windows path) give the same records.

**Acceptance Scenarios**:

1. **Given** the poller's exec and bound-query modes, **When** their existing tests run after the move, **Then** every
   written record (exit code, outcome, timeout handling, stdout/stderr files) is unchanged.
2. **Given** a timed-out exec, **When** it is recorded, **Then** the exit code is null as today.

### Edge Cases

- Output limit reached on standard output while standard error stays small (and the reverse): each stream has its own
  limit; either one reaching its limit gives `output_cap`.
- Both a time limit and an output limit are hit: the time limit wins (`timeout`), output kept up to the limits.
- A child that closes its streams but keeps running: the limit still applies to the process, not to stream end.
- Text to the child's standard input is written and the input is closed, so a child reading to the end does not hang.
  Giving both a text and a file for standard input is refused as `start_failed` before anything starts.
- Arguments with spaces, quotes or non-ASCII characters reach the child unchanged.
- A limit of zero bytes keeps no output and reports `output_cap` only if the child wrote something; a run that
  passed no limit and was not stopped reports `exited`.
- The existing command runner keeps its behaviour for its callers (no limits) unless a caller is moved explicitly.
- A Windows start failure that printed nothing under machine load (0xC0000142) is reported as `start_failed` with that
  code; the shared runner does not retry by itself (retry is a caller decision).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The platform seam MUST offer one bounded runner taking a program, its arguments and options (time limit,
  output limit and error limit in bytes, defaults 120 s, 16 MiB and 16 MiB; working folder; standard input as text
  or as a file path, empty and closed when neither is given; environment entries added to the inherited environment) and
  returning an outcome (`exited`, `timeout`, `start_failed`, `output_cap`), the exit code when the child exited,
  the kept output and error text, a `truncated` flag and a message.
- **FR-002**: On `timeout` the runner MUST stop the child and every process it started (Windows: the whole job; POSIX:
  the whole process group), including descendants the child started at any time before the stop, before returning.
- **FR-003**: The runner MUST keep reading both streams to the end after a limit is reached, discarding the excess, so
  the child is never blocked on a full pipe and the caller's memory stays bounded by the limits.
- **FR-004**: The runner MUST never throw; every failure is an outcome with a message.
- **FR-005**: A JSON form MUST run the child and parse its standard output, reporting a parse failure with the JSON
  parser's existing `json.*` code separately from the run outcome; a run that did not end in `exited` is not parsed and
  its JSON part carries the registry code for the run outcome (`proc.timeout`, `proc.output_cap`, `proc.start`).
- **FR-006**: The test harness runner and the checker's child class MUST stay independent: the shared runner is a
  separate product implementation and neither is edited by this feature, except that the evidence poller's one-shot
  runs (port query, non-Windows exec, plain exec) move to the shared runner after the paid window.
- **FR-007**: The evidence poller's recorded outputs MUST be unchanged by the move (same JSON records, files and exit
  codes, timeout recorded as a null exit code). The one intended behaviour difference is that a timed-out one-shot run
  now stops the child's descendants too. The poller's moved runs keep up to 64 MiB per stream; a larger output would
  be truncated (a second intended difference; no recorded poller output comes near that size).
- **FR-008**: The existing command runner MUST keep its signature and behaviour; its callers are not moved by this
  feature.
- **FR-009**: The tests MUST use a separate small test child program (not a shell builtin) so the four modes are the
  same on Windows, Linux and macOS.

### Key Entities

- **Run options**: time limit (seconds, default 120), output limit and error limit (bytes, default 16 MiB each), working
  folder, standard input text or file, environment additions.
- **Run result**: outcome, exit code (only for `exited` and `output_cap`), output, error, truncated, message.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 of 5 child modes (exit 3, timeout with grandchild, malformed JSON, 64 MiB error stream, missing
  program) give the expected outcome on the record platform.
- **SC-002**: After the timeout case, 0 processes of the child tree remain.
- **SC-003**: In the 64 MiB case the kept error text is exactly the limit (1 MiB) and the run returns normally; bounded
  memory is shown by construction (the runner reads in fixed blocks and keeps at most the limit per stream, reviewed in
  the code) since no memory or timing measurements are taken in the paid window.
- **SC-004**: The evidence poller's existing tests pass unchanged after the move (post-window).
- **SC-005**: 0 edits to the test harness runner and the checker's child class.

## Assumptions

- Implementation of the runner itself could be done before the window, but the whole feature is implemented after
  Dec 12 23:59 EST to keep the RC1 binaries' sources untouched in one place (WIN tag, conservative).
- No timing measurements are taken (paid window); time limits in tests are generous (2 s limit vs 120 s sleep).
