# Feature Specification: An egress capture names the attempt it observed

**Feature Branch**: `feat/g-privacy-2`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3800, found in the review of MG-1325. Ledger AC-1: a capture carries the run folder name, stage, cell and
attempt it observed, and the append is refused when any of them differs from the attempt being recorded. Ledger AC-2: a
capture whose hash is already in the ledger for another attempt is refused.

## Clarifications

### Session 2026-12-21

Answered with documented defaults (no blocking questions, project rule); each default is the cautious choice.

- Q: Does the capture keep its format name now that it must name the attempt? → A: No. It gets the next version number, and the
  earlier version is refused with a message that says it names no attempt. A changed meaning must be visible.
- Q: May two events of one attempt, such as "started" and "ok", use the same capture? → A: Yes. The rule is about another
  attempt.
- Q: Which reason is given when a capture is both used by another attempt and names another attempt? → A: "Already used", with
  the attempt it backs. That tells the operator where the file belongs.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A capture backs only the attempt it watched (Priority: P1)

An operator records that an attempt used no network and gives the egress capture, the small file that counted network use
while the attempt ran. The ledger accepts the capture only when it names the same run folder, stage, cell and attempt.

**Why this priority**: today a quiet capture from any other run is accepted as proof, so "observed" can be untrue.

**Independent Test**: append with planted captures that name the right attempt, and with captures that differ in one name.

**Acceptance Scenarios**:

1. **Given** a capture with every count 0 that names this run folder, stage, cell and attempt, **When** the attempt is
   recorded, **Then** the line says "observed none" with the capture's hash.
2. **Given** a capture that differs in exactly one of the four names, **When** the attempt is recorded, **Then** it is
   refused, the message says which name differs and shows both values, and the ledger file does not change.
3. **Given** a capture in the earlier form, which names no attempt, **When** the attempt is recorded, **Then** it is refused
   as unusable and the ledger file does not change.
4. **Given** a ledger written before this feature with an observed claim, **When** it is listed, **Then** it reads as before.

---

### User Story 2 - One capture backs one attempt (Priority: P1)

The ledger refuses a capture file that already backs another attempt, whatever the file says about itself.

**Why this priority**: the same proof used twice proves nothing the second time.

**Independent Test**: append with a capture whose hash is already on a line of another attempt.

**Acceptance Scenarios**:

1. **Given** a capture that backs attempt 1 of a cell, **When** the same file is given for attempt 2 or for another cell,
   **Then** it is refused as already used, the message names the attempt it backs, and the ledger file does not change.
2. **Given** a ledger in which another attempt already holds the hash of a capture that names the attempt being recorded,
   **When** the attempt is recorded, **Then** it is refused as already used.
3. **Given** an attempt with one event that holds a capture, **When** another event of the same attempt is recorded with the
   same capture, **Then** it is accepted.

### Edge Cases

- The capture shows network use and also names another attempt: refused; the network use is reported first, because it is
  the more serious finding.
- The capture is used by another attempt and names another attempt: "already used" is reported.
- The run folder is given with a trailing slash, as "." or through a relative path: its real folder name counts.
- The run folder is the root of a drive and so has no name: every capture is refused as naming another run folder.
- A name in the capture is missing, empty or of the wrong kind: the capture is unusable.
- Names are compared exactly, upper and lower case included.
- The same cell and attempt number in another stage is another attempt.
- An append without a capture is not changed by this feature.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An egress capture MUST name the run folder, stage, cell and attempt number it observed.
- **FR-002**: An append MUST be refused when any of the four names in the capture differs from the attempt being recorded. The
  message MUST name the first difference in the order run folder, stage, cell, attempt, with both values.
- **FR-003**: A capture that lacks one of the four names, the earlier version included, MUST be refused as unusable. The new
  form MUST have its own version number.
- **FR-004**: An append MUST be refused when the capture's hash is on a line of another attempt of the same ledger. An attempt is
  the same only when stage, cell and attempt number are all equal.
- **FR-005**: A refused append MUST leave the ledger file byte for byte as it was.
- **FR-006**: The ledger line format MUST NOT change, and ledgers written before this feature MUST stay readable.
- **FR-007**: The existing refusals (network use seen, unreadable capture, duplicate, order, double halt) MUST keep their codes.

### Key Entities

- **Egress capture**: three counts of network use, and now the run folder name, stage, cell and attempt it observed.
- **Attempt event**: a ledger line; unchanged.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `backlog.cap_0039.ac03_capture_names_its_attempt` passes the scenarios of US1 with each of the four names
  changed once. It fails when a capture taken from another attempt is accepted as observed.
- **SC-002**: `backlog.cap_0039.ac04_capture_used_once` passes the scenarios of US2. It fails when the same capture backs two
  attempts.
- **SC-003**: The existing attempt ledger tests pass; only their planted captures gain the four names.

## Assumptions

- This closes the limit written in MG-1325's assumptions. That spec stays as it was gated.
- Whatever makes the capture writes the names; this feature checks them. A capture edited by hand to name another attempt
  gets another hash and would be accepted: the ledger finds mix-ups, it does not prove who wrote the file.
- "In the ledger" means the ledger of the same run folder. The run folder name keeps captures of other runs out.
- No finished ledger holds a capture in the earlier form that has to be appended again.
- Planted ledgers and captures only; no provider, program run or network.
