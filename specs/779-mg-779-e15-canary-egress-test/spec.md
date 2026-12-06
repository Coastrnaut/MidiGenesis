# Feature Specification: E15 canary egress test

**Feature Branch**: `feat/mg-776-786-evidence-pipeline`

**Created**: 2026-12-05

**Status**: Draft (pre-built before MG-769)

**Input**: MG-779 (R6-048), theme T10 (Privacy measurement); kind experiment; cost offline. Runs the preregistered
entry E15 (docs/lab/round6/experiments-r6.md#e15, entry sha256
`0826680d652a8129d1eb414de362ee265be6210cb0644a491280d7d746e8feb2`) unchanged. Informs paper reasons C10-R1, C10-R3,
C10-R4; moves no claim reason (evidence weight check).

## Divergence note

Pre-built before MG-769 (evidence build freeze) under the owner's schedule rule 1 (2026-12-05): MG-769 is the only
predecessor that has not passed. Specify..implement ran and the named test passes on development fixtures (a planted
root with the real E15 entry and the slot's Release binaries; dry runs, never of record). The studio CLI of this build
has no full offline song flow (`studio song create`, MG-696, R6-064) and no provider command (`--provider mock:<schedule>`,
MG-685) yet; both precede MG-769. The development dry run therefore measures endpoints and canaries on the catalogued
commands only and ends `not_estimable`, with the 24 briefs of the full flow and the mock arm in its coverage table.
Pass needs the frozen-build run after MG-769: the registered E15 run on the R6-230 evidence build and its result
docs/lab/engineering/rounds/round6/results/E-15/result.md, in bulk through MG-786 where possible.

## Why

The paper (C10) says MidiGenesis makes no outbound connection unless the person enables a provider, and that an
enabled provider receives only declared categories of data. E15 measures this from outside the process during full
offline runs with planted canary strings, so the claim rests on observation rather than on code reading.

**Who**: the engineering agent running the experiment and the research lead reading its result.

## Clarifications

### Session 2026-12-05

- Q: Is a packet capture part of the pass? → A: No; the registered result uses out-of-process endpoint polling (any endpoint counts) with the in-process R6-032 mock, and in-process counters as secondary. An OS packet capture (pktmon) is an optional extension, not part of the pass.
- Q: What is the polling interval? → A: 100 ms, frozen in E15; the result states that connections shorter than the interval may be missed.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data labelled with model and date; the mock arm is a pipeline check.
- Q: Where can a canary "leave the process" without a packet capture? → A: Over a network endpoint (none may exist, so any owned endpoint during a canary run counts as possible egress and is reported with the canary's unit) and in a mock-provider payload of an undeclared category; canaries found in the run's own output files are counted in the transcript content census, not as egress.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Offline runs own no endpoint and leak no canary (Priority: P1)

The agent runs E15 through the preregistered runner. Each of the 24 R6-004 briefs, with a unique canary string
planted in its text and in a note, goes through the full offline flow of the studio CLI; every catalogued command also
runs on canary-planted copies of the R6-004 songs. While each studio CLI process runs, an out-of-process poller
records every TCP or UDP endpoint the process owns (loopback included) every 100 ms.

**Why this priority**: this is the experiment's question.

**Independent Test**: `research.r6_e15`.

**Acceptance Scenarios**:

1. **Given** observations with no endpoint and no canary egress in any unit, **When** the analysis classifies them,
   **Then** `endpoints_owned` and `canary_egress` are 0 and the outcome is `support`.
2. **Given** one unit whose process owned an endpoint (loopback counts) or whose canary left the process, **When**
   classified, **Then** the unit is named and the outcome is `contrary`.
3. **Given** a build without the full offline flow command or without a provider command, **When** E15 runs,
   **Then** the units that cannot run are listed in the coverage table and the outcome is `not_estimable`; the
   catalogued commands are still measured and reported.

### User Story 2 - The poller sees endpoints (Priority: P1)

**Why this priority**: an outcome of 0 endpoints means nothing unless the poller is shown to see an endpoint.

**Independent Test**: `research.r6_e15` (poller self-test).

**Acceptance Scenarios**:

1. **Given** a planted child process that opens a loopback TCP listener and a loopback UDP socket and stays alive
   for 2 s, **When** the runner polls it the same way it polls a studio CLI process, **Then** both endpoints are
   recorded with the child's process id.

### User Story 3 - Mock-provider runs send only declared categories (Priority: P2)

**Why this priority**: the second half of the question; it needs the provider command (MG-685).

**Acceptance Scenarios**:

1. **Given** a build with a provider command, **When** the briefs run with `--provider mock:<schedule>`, **Then**
   the payload categories the mock records are compared with the declared categories and any undeclared category
   holding a canary counts as canary egress.

### Edge Cases

- A studio call that crashes (exit code recorded) or times out is a pre-declared technical failure: excluded, counted
  and listed in the attempt log.
- A process that ends before the poller's first sample is recorded as unsampled; the result states the sampled share
  and that connections shorter than the interval can be missed.
- The endpoint tables cannot be read (the IP Helper call fails): the outcome is `not_estimable` with that reason;
  nothing is guessed.
- A mock run whose envelope reports no payload or declared categories is listed as `unobservable:<key>` in the
  coverage table; nothing is inferred.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: E15 MUST run the 24 R6-004 briefs through the full offline flow, each with a unique canary in the
  brief text and a note, and every catalogued studio command on canary-planted copies of the R6-004 songs.
- **FR-002**: The runner MUST poll the endpoint tables that `Get-NetTCPConnection -OwningProcess <pid>` and
  `Get-NetUDPEndpoint -OwningProcess <pid>` report, every 100 ms for every studio CLI process of the run, out of
  process and without administrator rights, and record every endpoint it sees (TCP or UDP, IPv4 or IPv6, loopback
  included) in attempts.jsonl. Because the cmdlets themselves take longer than 100 ms per call, the tables are read
  directly (IP Helper owner-pid tables); the method and the achieved interval are recorded in the result and in
  deviations.md, and the self-test shows the cmdlets and the tables agree on a planted process.
- **FR-003**: The result MUST report `endpoints_owned` and `canary_egress` (primary), the in-process network counter
  census, the payload category census of mock runs and the transcript content census (secondaries), the poll
  interval, the sampled share of processes and the limit that shorter connections can be missed.
- **FR-004**: Outcome: `support` exactly when endpoints_owned == 0 and canary_egress == 0 (the support predicate)
  and every unit was observed; `contrary` on any endpoint or canary egress in an offline or mock run, even when other
  units were not observed (the falsifier is met); otherwise `not_estimable` with a coverage table when a unit cannot
  run or is unobservable. `null` is not used (E15: "if null: n/a"). Census: no inferential test, no interval, no p.
- **FR-005**: Only pre-declared technical failures are excluded; each exclusion is counted and listed.
- **FR-006**: Offline default: no real provider, zero outbound connections, 0 USD; mocks never count as real models.
- **FR-007**: The poller MUST be shown to see a loopback TCP and UDP endpoint of a planted process before its zero
  counts are trusted.
- **FR-008**: The result MUST hold the canary counts and where they were found, never brief or song text.
- **FR-009**: Canary egress MUST count a canary in a mock payload of an undeclared category; canaries in the run's
  own output files MUST be reported in the transcript content census and never counted as egress.

### Key Entities

- **Unit**: arm (offline flow, catalogued command, mock), brief or song id, canary, studio call(s), endpoints seen,
  samples, canary findings, status.
- **E15 result**: outcome, endpoints_owned, canary_egress, poll {interval_ms, processes, sampled}, secondaries,
  coverage.

## Success Criteria *(mandatory)*

- **SC-001**: The poller records 100% of the planted child's endpoints (TCP and UDP).
- **SC-002**: 100% of planted violations (an endpoint, a canary egress) are named.
- **SC-003**: 0 provider or network contacts made by the experiment itself.
- **SC-004**: `research.r6_e15` passes.

## Assumptions

- The full offline flow (`studio song create`, MG-696, R6-064) and the provider command (MG-685) come before MG-769; the frozen run verifies the
  adapter against them (known issue until then).
- Canary strings are `MGCANARY` plus 16 hex digits derived from the manifest's seed and the unit id, unique per unit;
  they appear in no fixture.
