# Feature Specification: Attempt ledger network claim and double-halt rule

**Feature Branch**: `feat/g-privacy`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-1325 (CAP-0039, experiment runner (mg_evidence), operator, persist; R-IDEA-30421, R-IDEA-8032,
R-IDEA-10966). AC-1 "back no network claim egress capture": network none is backed by a capture or labelled declared
(fail: network none written with no capture or label); test `backlog.cap_0039.ac01_back_no_network_claim_egress_capture`.
AC-2 "rerun provider halt same cell": attempt 1 kept, one rerun made, double halts reported (fail: second halt triggers
third attempt); test `backlog.cap_0039.ac02_rerun_provider_halt_same_cell`. The research finding behind AC-1: a run's
"network: none" and zero provider calls were declared, not observed.

## Clarifications

### Session 2026-12-20

- Q: How does the operator make the no-network claim on the command line? → A: `--network none`, with an optional `--egress-capture FILE`; the tool, never the operator, writes the label (`observed_none` or `declared_none`) (FR-001).
- Q: Is the double-halt refusal also applied to attempt 2 after a single halt, or only to attempt 3 and higher? → A: Only after the second halt: with halts at 1 and 2 that is attempt 3 and higher; the attempt after one halt is the one allowed rerun (FR-005).
- Q: Does the capture file's content go into the ledger? → A: No; only its SHA-256 (64 lowercase hex), so a reader can match the line to the kept capture (FR-001).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A "no network" claim says how it is known (Priority: P1)

An operator records an attempt of a cell in the stage's attempt ledger and claims the attempt used no network. If the
operator gives an egress capture of the attempt (counters of transport attempts, network objects and host lookups),
and every counter is zero, the event records the claim as observed together with the capture's fingerprint. Without
a capture, the event records the claim as declared. A capture that shows any egress refuses the claim. A ledger line
that says only "none" (neither observed nor declared) is treated as a damaged ledger.

**Why this priority**: a reader must never take a declared "no network" for a measured one.

**Independent Test**: append events with and without a planted capture and read the ledger back.

**Acceptance Scenarios**:

1. **Given** a planted capture with all counters 0, **When** an attempt is appended with the no-network claim and the
   capture, **Then** the event says `observed_none` and carries the capture's SHA-256.
2. **Given** no capture, **When** the claim is made, **Then** the event says `declared_none` and carries no capture hash.
3. **Given** a capture with 1 transport attempt, **When** the claim is made, **Then** the append is refused
   (`evidence.attempt_ledger.egress_observed`), nothing is written.
4. **Given** a ledger line whose network value is a bare "none", **When** the ledger is read, **Then** it is refused as
   damaged.
5. **Given** an append without the claim, **When** it is written, **Then** the line is byte-identical to the format
   before this feature (no network field).

---

### User Story 2 - A provider halt gets exactly one rerun (Priority: P1)

A cell halts on a provider spend refusal at attempt 1. The rerun is the same cell as attempt 2; attempt 1's events are
kept. If the rerun halts too, the ledger reports the cell as a double halt and refuses any
further attempt of that cell.

**Independent Test**: append attempt 1 halt, attempt 2 halt, then try attempt 3; list the ledger.

**Acceptance Scenarios**:

1. **Given** attempt 1 spend_refusal, **When** attempt 2 started is appended, **Then** it is accepted and attempt 1's
   line is unchanged.
2. **Given** attempts 1 and 2 both spend_refusal, **When** any attempt 3 event is appended, **Then** it is refused
   (`evidence.attempt_ledger.double_halt`) and nothing is written.
3. **Given** that ledger, **When** it is listed, **Then** the result names the cell under double halts (JSON
   `double_halts`, text line `double halt: <cell>`).
4. **Given** attempt 1 spend_refusal and attempt 2 ok, **When** listed, **Then** no double halt is reported.
5. **Given** spend_refusal at attempts 1 and 3 (number 2 skipped), **When** attempt 4 is appended, **Then** it is refused
   as a double halt.

### Edge Cases

- Halts at attempts 1 and 3 (number 2 skipped) are a double halt too: attempt 4 is refused.
- A rate limit (429) is not a halt (it never switches keys); only `spend_refusal` counts.
- A capture file that cannot be read, does not carry the schema id `mg.evidence.egress_capture/1`, or lacks one of the
  three counters as a whole number of 0 or more is refused as unusable (`evidence.attempt_ledger.capture`).
- A capture given without the claim, or a claim value other than "none", is a usage error and nothing is written.
- A ledger line with a declared claim and a capture hash, or a capture hash and no claim, is damaged.
- The announced lane switch writes through the same rules (it appends attempts 1 and 2 only).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An append MAY carry a no-network claim; with a capture whose counters are all 0 it is recorded as
  `observed_none` with the capture's SHA-256; without a capture as `declared_none`.
- **FR-002**: A capture with any counter above 0 MUST refuse the append (`evidence.attempt_ledger.egress_observed`); an
  unusable capture (Edge Cases) MUST refuse it (`evidence.attempt_ledger.capture`). Neither writes anything.
- **FR-003**: The reader MUST refuse a line whose network value is anything other than `observed_none` or
  `declared_none`, an `observed_none` without a 64-character lowercase hex capture hash, a `declared_none` with a capture
  hash, or a capture hash without a claim (`evidence.attempt_ledger.damaged`).
- **FR-004**: Lines without the claim MUST keep the existing byte format.
- **FR-005**: For a cell with a `spend_refusal` event at two different attempts (normally 1 and 2), any event of an
  attempt higher than the second halted one MUST be refused, so skipping an attempt number never buys another rerun.
- **FR-006**: The list MUST report every double-halted cell.
- **FR-007**: Attempt 1's lines are never changed by a rerun (append-only, unchanged).

### Key Entities

- **Attempt event** (mg.evidence.attempt/1): gains optional `network` and `capture_sha256`.
- **Egress capture**: a JSON object with the schema id `mg.evidence.egress_capture/1` and whole-number (0 or more) `transport_attempts`, `network_objects`, `host_lookups`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `backlog.cap_0039.ac01_back_no_network_claim_egress_capture` passes: the 5 scenarios of US1 and the capture and
  damaged-line edge cases.
- **SC-002**: `backlog.cap_0039.ac02_rerun_provider_halt_same_cell` passes: the 5 scenarios of US2 and the rate-limit
  edge case.
- **SC-003**: The existing attempt-ledger and lane-switch tests stay green.

## Assumptions

- The capture is produced by whatever observes the run (for example the in-process counters E15 reads); this feature
  records and checks it, it does not capture traffic itself.
- The capture does not name the attempt it observed. The ledger keeps its hash, but a capture taken from another run
  would be accepted; matching the kept capture to the attempt stays with the operator.
- Planted ledgers and captures only; no provider, CLI or network.
