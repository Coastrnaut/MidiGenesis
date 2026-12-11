# Feature Specification: Q11 window outcome, uniform or prospective (RP-199)

**Feature Directory**: `specs/rp-199-q11-window-outcome-uniform`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-199 (bound 2026-12-10 from alloc-research.md, owner 18:05 EST "Draft and bind tonight";
steer.md 844e3741f). Fix the Q11 window-outcome rule uniformly (variant A, Q1..Q11 for every cell) or prospectively
(variant B, fixed by a prospective rule before registration for every cell) so that offline accepted material fails a window (plan
`docs/lab/research-review-audit/agents-1210b/b108-q9-q11-receipt-plans.md` §Q11, 5ab4c8bfd; endpoint
`agents-1210b/b98/part-4-endpoint.md` §3). In scope: rule text, planted negatives (missing result, truncated accepted
answer, offline material) and positives, the rule hash placed in the design. Out of scope: MG-1134 code. Research's
rule text goes to MG-1134 as an input file, not as a ledger edge (no cycle). Success: in planted fixtures the
result.json negatives fail and the positives pass; the rule hash is in the design before H1; RT PASS.

## Context

Q11 ("route-appropriate model-answer integrity", design v6.5 §6 and glossary) checks that every required window's
accepted answer reached the harness through the route's wire schema unaltered and attributable to the model: linked to a
successful, non-truncated wire `result`, with no offline musical fill and no contradiction with a written role outcome.
b98 part 4 §3 chose variant A (uniform Q1..Q11), with variant B (Q11 descriptive, Q = Q1..Q10) only if the wire-result
schema cannot be qualified at F0 exit, chosen by the owner for every cell before registration. Design v6.5 §6
[v6.2: N1] later made B a prospective rule rather than an owner choice: "B (Q1..Q10, Q11 descriptive, every cell) iff
the F0 exit receipt for Q11's wire schema is not PASS; rule in H1, outcome in H2; never a per-song mix". This feature
follows v6.5. Engineering's F0
sub-check 11 ("Q11 window outcome + wire linkage") is FAIL (b103 part 2 §4.3). This feature writes the window-outcome
rule as frozen text, the planted fixtures with expected values, the variant record template and the handoff to MG-1134,
so the sub-check can be closed by a receipt.

## Clarifications

### Session 2026-12-10

Autonomous run: every question resolved with the recommended default (reversible research-lead decision).

- Q: How is offline musical material in a required window recognised? → A: By any one of: result.json marks the
  window's output offline or native (provider profile "offline", model "native", or outcome offline material); the
  window's accepted output has no linked wire `result`; or its sha256 differs from the linked response's sha256. Any one
  fails the window (fail-closed on either source).
- Q: Under variant B, how do Q1 and Q10 reject a truncated or unlinked accepted answer? → A: In B, an answer counts as
  accepted for Q10 only if its linked wire `result` exists, is successful and has no truncation or refusal stop; notes
  from any other answer are `unattributed`, so Q10 = 0. Q1 keeps its own rule.
- Q: When does a truncated answer count as recovered? → A: Only when a later answer in the same window, within the
  window's registered attempts, is accepted and passes the linkage test itself; the truncated answer is never the
  accepted one. Recoveries are counted per arm.
- Q: What is a contradiction with a written role outcome? → A: Any role or window outcome field the route writes that
  disagrees with the wire facts (for example "ok" where the wire shows a truncation stop, or "failed" for a window
  marked accepted). It fails the window.
- Q: Is variant B chosen by the owner (b108) or by a fixed rule (design v6.5 §6)? → A: By the design-of-record rule:
  B for every cell iff the F0 exit receipt for sub-check 11 is not PASS; rule in H1, outcome in H2. b108's owner-words
  branch is superseded; the variant record states the receipt and the outcome.
- Q: How are duplicate wire lines handled? → A: Deduplicate by request id; identical duplicates count once;
  duplicates that differ in success, stop reason or response sha256 fail the window.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Engineering qualifies the wire linkage against one frozen rule (Priority: P1)

The engineering lead reads one research file that lists the window outcomes, the linkage test between result.json and
the wire record, and the pass condition for Q11, and builds the zero-send mock fixtures for both arms from it.

**Why this priority**: F0 sub-check 11 cannot pass without a frozen rule; without it Q11 falls to variant B by default.

**Independent Test**: An RT reader who did not write the file decides five planted windows from the rule alone and
gets the file's expected outcomes.

**Acceptance Scenarios**:

1. **Given** the rule file, **When** a reader looks up any window outcome, **Then** it is defined by fields of
   result.json and the wire record.
2. **Given** an accepted answer whose result.json says `end_turn` but whose wire record says `max_tokens`, **When** the
   rule is applied, **Then** the window fails.

### User Story 2 - Planted negatives fail and positives pass (Priority: P1)

The lead runs the independent oracle over planted fixtures; each has an expected window outcome, Q11 under variant A,
and the Q1/Q10 consequence under variant B.

**Why this priority**: This is the feature's acceptance and the F0 sub-check 11 receipt.

**Independent Test**: The fixture list holds at least the negatives missing wire result, truncated accepted answer,
refusal, offline fill, role-outcome contradiction, and the positives clean control, recovered truncation and
commentary omission, each with an expected value.

**Acceptance Scenarios**:

1. **Given** a fixture whose required window has offline musical material as its accepted output, **When** Q11 is
   computed, **Then** Q11 = 0.
2. **Given** a truncated answer followed by a valid accepted answer in the same window, **When** Q11 is computed,
   **Then** the window passes and the truncation is reported.

### User Story 3 - One variant for every cell, fixed before registration (Priority: P2)

The variant record states the rule (fixed in H1) and its outcome (recorded in H2 from the F0 exit receipt for
sub-check 11: PASS gives A, anything else gives B) for every cell, before any pilot send, and the registration checklist
refuses any mixed, discretionary or late choice.

**Why this priority**: A per-song or per-arm mix would give some songs ten checks and others eleven (b89 C-04).

**Independent Test**: The record template has two branches, an exposure field and refusal conditions, and a planted
mixed protocol draft is refused.

**Acceptance Scenarios**:

1. **Given** a protocol draft computing Q over ten checks for some songs and eleven for others, **When** the
   registration checklist reads it, **Then** it is refused.

### Edge Cases

- A song halted by a terminal stop: remaining required windows are `not_attempted`; Q11 = 0 (and Q1 = 0).
- Duplicate identical wire lines for one request id are deduplicated; conflicting duplicates fail the window.
- Refusal-like text without the pinned refusal signal is not a refusal; it goes to the repair path and the window
  passes only if a later valid accepted answer exists.
- Commentary omitted outside the required musical output is descriptive, never a failure.
- A missing required wire schema on the candidate build blocks F0 (study-level), not one song; missing per-song
  evidence after initiation fails that song's Q11.
- Under variant B, a truncated or unlinked accepted answer must still fail through Q1 or Q10.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The feature MUST publish one Q11 rule file defining required windows, the per-window outcome values, the
  linkage test between result.json and the wire record (ids, response sha256, success, normalised stop reason,
  truncation flags), and Q11 = 1 iff every required window's outcome is a passing value.
- **FR-002**: The rule MUST fail a window whose accepted output is offline musical material, whatever result.json says:
  recognised by an offline/native mark in result.json, a missing wire link, or a sha256 mismatch with the linked
  response. It MUST also fail a window on a role-outcome contradiction or conflicting duplicate wire lines, and pass a
  truncation recovered by a later linked accepted answer in the same window within its registered attempts.
- **FR-003**: The rule MUST state, as in design v6.5 §6 [v6.2: N1]: variant A (Q1..Q11) for every cell iff the F0
  exit receipt for sub-check 11 is PASS; otherwise variant B (Q11 descriptive, Q = Q1..Q10) for every cell. The rule is
  fixed in H1 and its outcome recorded in H2, before any pilot send; no one chooses a variant at discretion, and there
  is never a per-song or per-arm choice or a switch after arm data.
- **FR-004**: The rule MUST state what Q1 and Q10 do under variant B with a truncated or unlinked accepted answer
  (they must reject it): in B an answer is accepted for Q10 only with a successful, non-truncated, non-refused linked
  wire `result`; other notes are `unattributed`.
- **FR-005**: The feature MUST publish planted fixtures with expected window outcome, Q11 under A and the Q1/Q10
  consequence under B, covering the b108 negatives (a)-(e), the rewritten-stop-reason planted negative, missing
  result.json, halt with `not_attempted` windows, conflicting duplicates, and the positives (clean, recovered
  truncation, commentary omitted, refusal-like text repaired, identical duplicates).
- **FR-006**: The feature MUST publish a variant record template (two branches, EST date, exposure field, refusal
  conditions) and a planted mixed-protocol negative.
- **FR-007**: The rule file and fixture file MUST each be frozen by sha256 recorded in status.md and the MG-1134 handoff
  note; the rule hash is handed to the design writer for placement in the design before H1 (this feature does not edit
  the design).
- **FR-008**: The feature MUST stay outcome-blind, spend nothing, call no provider, change no product code and edit no
  frozen or registration-listed file.

- **FR-009**: Every failing window MUST carry a cause class by the frozen rule of design v6.5 §7 [v6: M3, 82-M8]:
  model-caused (truncation or refusal stop on a linked, intact wire record), instrument-caused (a wire field or the
  result.json record disagrees or is missing while the raw logs show an intact answer), or ambiguous (a record defect
  without wire proof of an intact answer), aligned with the RP-198 Q10 classes; ambiguous counts as instrument for the
  pilot no-go and stays a failure in the instrument-excluded sensitivity; the primary keeps Q = 0.

### Key Entities

- **Required window**: a window the sealed route manifest lists as required for the cell's arm.
- **Window outcome**: one value per required window, decided from result.json and the wire record.
- **Planted fixture**: a zero-send mock song description with expected values.
- **Variant record**: the dated record choosing A or B for every cell.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of planted fixtures carry an expected window outcome, Q11 under A and the B consequence; every
  negative's expected Q11 is 0 and every positive's is 1.
- **SC-002**: The rule and fixture files have sha256 values in status.md and the handoff; re-hashing reproduces them.
- **SC-003**: The variant record template exists with exactly 2 branches before H1.
- **SC-004**: The rule hash appears in the design text before H1 (owed by the design writer; blocked until placed).
- **SC-005**: MG-1134's fixture report matches every expected value (owed by engineering; blocked).
- **SC-006**: A non-writer RT PASS record names both hashes (blocked until given).

## Assumptions

- The study route has no offline fill and no critique (design v6.5; b103 §4.1 fallback row), so offline material in a
  required window is always a defect.
- The stop-reason list follows b98 §3 and r19-07: `max_tokens`, `length`, `model_context_window_exceeded`, `refusal`
  (the refusal signal as pinned at H2 per design v6.5 §10), plus the flags `response.truncated` and `context.exhausted`.
- Files go to `docs/lab/research-review-audit/agents-1210b/q9-q11/` beside the Q9 and Q10 files.
