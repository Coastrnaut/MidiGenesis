# Feature Specification: Paid-run guards before the first send and after a spend refusal (MG-1335)

**Feature Branch**: `feat/spec-ahead-1` (spec ahead; no branch of its own)
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-1335 (CAP-0049, "spend ledger, operator: guard"). AC-1: refuse paid run wrong dirty build: the
preflight refuses a wrong build or dirty tree (test `backlog.cap_0049.ac01_refuse_paid_run_wrong_dirty_build`; planted
failure: the preflight runs after the first send). AC-2: stop driver after consecutive zero token refusal: the driver
stops after the refusal and a mocked-400 test passes (test `backlog.cap_0049.ac02_stop_driver_after_consecutive_zero_t`;
planted failure: the driver keeps sending later rows on the dead key).

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Which paid profile does the AC-1 run test use? → A: A `jan1` profile with a planted spend journal (a paid kind, so
  the strict profile route applies), plus the matching clean build as the control.
- Q: How does the AC-1 test know no entry started? → A: The test's stand-in program appends one line to a calls file
  beside itself each time it is started as an entry; zero lines means no entry and no send.
- Q: Which files may a refused run still write? → A: Its own run records (the refusal is recorded, as today); the spend
  journal must stay byte-identical and no entry may start. "Nothing written" applies to spend and entries only.
- Q: How does the AC-2 test put the real HTTP provider inside the driver? → A: In-process: a test-only route wraps the
  HTTP Claude provider aimed at a loopback mock server and is handed to the factory runner; no product API route is added
  to the factory, and the command path stays covered by the existing CLI-route test.
- Q: Does "consecutive" mean the driver waits for two refusals? → A: No; the first zero-token spend refusal stops it
  (Edge Cases); a second refusal of the same cell is the existing double-halt rule of the attempt ledger.

## Background

**What is already on main** (named, not rebuilt):

- The registered-run preflight refuses a wrong build (`wrong_build`: the build's version or folder does not match the
  frozen record) and a dirty tree (`dirty_tree`), and it is covered by the existing preflight self-test (cases
  `version_mismatch`, `not_frozen_folder`, `dirty_tree`). Those cases call the preflight command on its own; no test runs
  a paid registered run on a wrong or dirty build and proves that no entry (and so no send) started.
- The song factory stops a run at the first spend, credit, usage-limit or login refusal (`factory.spend_refusal`, exit
  5), sends nothing after it, and pauses on a rate limit; this is tested with planted provider answers and with a planted
  Claude Code CLI usage-limit reply (cell 2 refused, cell 3 never started).
- The HTTP Claude provider classifies a 400 "You have reached your specified API usage limits" reply as a spend limit
  (tested against a loopback mock server).
- The paid-run client (`mg_real_run`) halts every further send of its run after any failure or refusal; it is never run
  by a test.

**The gap**: no test joins the two halves of AC-2: a real HTTP 400 spend reply from a loopback mock server, read by the
HTTP provider, inside a driver that then must stop. And AC-1's failure mode (the check happens only after a send) is not
tested on the run command itself.

**Who runs what**: paid runs are started by the owner or the operator on an approved cap and GO; an agent never starts
a paid run, never sends to a real provider and never reads a key. This feature delivers two planted tests and, only if a
test exposes a gap, the smallest fix that closes it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A paid run on a wrong or dirty build never starts (Priority: P1)

The operator starts a paid registered run. If the build does not match the frozen record or the tree has uncommitted
changes, the run is refused before its first entry starts, so nothing is sent and the lane's spend journal is untouched.

**Why this priority**: AC-1; a run on the wrong build spends money on results that cannot count.

**Independent Test**: on planted roots and builds with a paid profile and spend journal, the run command is refused with
the stated code; the stand-in program records zero entry starts and the spend journal is byte-identical.

**Acceptance Scenarios**:

1. **Given** a paid profile and a build whose version differs from the frozen record, **When** the operator starts the
   run, **Then** it is refused with `wrong_build`, no entry starts and the spend journal is unchanged.
2. **Given** a build copied outside the frozen folder, **When** the run starts, **Then** it is refused with
   `wrong_build` and no entry starts.
3. **Given** a tree with an uncommitted change, **When** the run starts, **Then** it is refused with `dirty_tree` and
   no entry starts.
4. **Given** the matching clean build, **When** the run starts, **Then** the preflight passes, the lines of the spend journal stay as they were (a booking may be added) and the first entry
   starts (control case, stand-in only).

---

### User Story 2 - The driver stops at a zero-token spend refusal (Priority: P1)

A paid driver sends rows one after another. When the provider answers a row with a spend refusal (an HTTP 400 usage-limit
reply with no tokens), the driver stops: no later row is sent on that key, the refused row is kept as attempt 1 for a
rerun of the same cell on a later approved key, and the stop is announced, never silent.

**Why this priority**: AC-2; a driver that keeps sending on a dead key wastes rows and can book phantom spend.

**Independent Test**: a loopback mock server answers row 1 normally and row 2 with the 400 usage-limit reply; the
driver, using the real HTTP provider pointed at the mock server, stops with the spend-refusal result; the server sees
exactly two requests; rows 3 and 4 never start; row 2's record is refused with zero reported tokens.

**Acceptance Scenarios**:

1. **Given** four rows and a mock server whose second reply is the 400 usage-limit reply, **When** the driver runs,
   **Then** it stops with `factory.spend_refusal` (exit 5), the server received exactly 2 requests and rows 3-4 have no
   attempt.
2. **Given** the same run, **When** its records are read, **Then** row 2 is recorded refused with zero reported tokens,
   as attempt 1, and is open for a rerun of the same cell (no attempt 2 made automatically).
3. **Given** a mock server whose second reply is a 429 rate limit, **When** the driver runs, **Then** it pauses and does
   not record a spend refusal (a 429 never counts as one and never switches keys).
4. **Given** a mock server whose second reply is a 400 that is not a spend reply (a malformed request), **When** the
   driver runs, **Then** the outcome follows the existing failure rules and is not reported as a spend refusal.

### Edge Cases

- "Consecutive": the driver stops at the first zero-token spend refusal; it never waits for a second one. A refusal that
  arrives after tokens were reported is a spend refusal too (the existing classifier decides; unchanged).
- The 400 reply carries no tokens: the run books it under the existing rules (reservation held as worst case until
  reconciled); this feature changes no booking.
- Credentials: the mock server sees a test value only; the provider's redaction keeps it out of every record (existing
  check).
- Song kinds: not applicable (no song is edited and no track, chord, note or region lock is involved).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A paid registered run (profile of a paid kind with a spend journal) on a build whose version or folder does
  not match the frozen record MUST be refused with `wrong_build` before its first entry starts.
- **FR-002**: The same run on a tree with uncommitted changes MUST be refused with `dirty_tree` before its first entry
  starts.
- **FR-003**: A refusal under FR-001 or FR-002 MUST leave the spend journal byte-identical and start no entry; the
  refusal is recorded in the run's own records as today.
- **FR-004**: The acceptance test for AC-1 MUST drive the run command itself (not only the preflight command) and count
  entry starts with the stand-in program.
- **FR-005**: A driver row answered by an HTTP 400 spend reply MUST stop the run: no row that had not started is started; rows
  already on their way (at most jobs - 1) finish and are kept; the result is the spend-refusal stop, and the stop is announced. The
  test adds jobs = 2 with 6 rows, where row 2 is refused: in events.log no "start" line comes after the line of the refusal.
- **FR-006**: The refused row MUST be kept as attempt 1 with zero reported tokens and no automatic attempt 2; a rerun is
  only the same cell on a later approved key, started by the operator.
- **FR-007**: A 429 rate limit MUST NOT be treated as a spend refusal and MUST NOT switch keys; a non-spend 400 keeps the
  existing failure handling (MG-5006 FR-003: the run stops under its own name, `factory.unknown_failure`).
- **FR-008**: The acceptance test for AC-2 MUST use the real HTTP provider against a loopback mock server and count the
  server's requests; zero outbound connections beyond loopback, and mock results never count as real model results.
- **FR-009**: Reservation before send, no automatic resend and no silent switch of provider or key stay unchanged; the
  tests never read a key or credential.
- **FR-010**: If a test shows a send before the build refusal or a send after the spend refusal, the fix MUST be the
  smallest change that moves the refusal before the first entry or stops the driver; otherwise no product code changes.

### Key Entities

- **Paid registered run**: a run with a paid profile kind and a spend journal, started by the operator.
- **Entry start**: the moment a run starts one entry program, the first point at which a send can happen.
- **Spend refusal**: a provider answer classified as a spend, credit or usage limit; here the HTTP 400 usage-limit
  reply with zero tokens.
- **Row**: one cell of a driver's plan, sent once per attempt.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of the three planted wrong or dirty build cases, the run is refused with the stated code and zero
  entries start; the control case starts its first entry.
- **SC-002**: In the planted spend-refusal case, the mock server receives exactly 2 requests for a 4-row run and rows 3-4
  have no attempt.
- **SC-003**: The 429 and non-spend 400 control cases are never reported as a spend refusal.
- **SC-004**: The existing preflight self-test, factory runner and resilience tests pass unchanged.

## Traceability

- AC-1 → User Story 1, FR-001..FR-004, SC-001. AC-2 → User Story 2, FR-005..FR-008, SC-002, SC-003. Safety → FR-009,
  FR-010, SC-004.

## Clarifications

### Session 2026-12-30

The sentences of research's outside read of 2026-12-25 (ledger notes, group LL) are in FR-005, the tasks and the assumptions.

- Q: Research's sentence for the case plain_400 said 4 requests. Does it still hold? → A: No, research has withdrawn it. MG-5006 FR-003 says that after any other failure the batch must not start another song, unless a rule names
  that failure. Research's sentence now: "Case plain_400: 2 requests; cell 1 is replied, cell 2 is other/failed, cells 3 and 4 are not sent, and the halt does not name a spend refusal." The product isn't changed: that would loosen a stop.
- Q: plain_400 and spend_400 both give 2 requests and a stop. What tells them apart? → A: The class and the state of cell 2 (other/failed against spend/refused) and the words of the stop. The case all_good (4 requests, 4 replied cells)
  is the only one that shows that the run doesn't always stop after two requests.
- Q: How does the test count entry starts? → A: It plants its own runner script, passed with --runner and --python; its first act is one line in `starts.txt` in the case folder.

## Assumptions

- MG-1335 covers the song factory; MG-1353 covers the lane recorder of mg_evidence. Neither repeats the other's test.

- "The driver" is read as the in-repository driver that sends rows and can be tested: the song factory runner. The
  paid-run client `mg_real_run` already halts after any failure and is never run by a test (it has no mock-server seam and
  none is added, since a configurable endpoint on the paid client would weaken the host allowlist); its halt stays as
  it is. Smallest testable reading, recorded as a lead-reversible default.
- "Consecutive zero token refusal" is read as "the first zero-token spend refusal stops the driver".
- The paid lanes themselves are owner- or operator-run only.
