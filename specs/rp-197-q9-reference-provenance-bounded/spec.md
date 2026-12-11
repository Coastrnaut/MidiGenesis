# Feature Specification: Q9 reference provenance, bounded domain and uniform fallback (RP-197)

**Feature Directory**: `specs/rp-197-q9-reference-provenance-bounded`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-197 (bound 2026-12-10 from alloc-research.md, owner 18:05 EST "Draft and bind tonight";
steer.md 844e3741f). Fix the Q9 endpoint rule of the 400 USD study design before freeze: independent reference
provenance, a bounded domain for the arm-neutral tool screen and one uniform descriptive fallback. Plan
`docs/lab/research-review-audit/agents-1210b/b108-q9-q11-receipt-plans.md` §Q9 (5ab4c8bfd); cases
`agents-1210b/b76/r19-07-primary-rubric-cases.md` (8f4e81db2); endpoint `agents-1210b/b98/part-4-endpoint.md` §1.
Calibration uses synthetic cases only, by a blind Q9 reviewer (Q9R). In scope: rule text, planted pass and fail cases
with expected values, fallback text, the census receipt check. Out of scope: the census tool (engineering MG-1145, B2
GEN adapter G1). Success: rule text frozen by hash; planted cases give the expected values; fallback text fixed before
H1; Q9R PASS; the census receipt names every reference source.

## Context

Q9 is one of the eleven pass/fail checks (Q1..Q11) that decide whether a song of the 400 USD study qualifies (design
v6.5 §6 and §8). Q9 asks whether listed reference material leaked into the song: 9a empty initial state, 9b no injected
reference, 9c no overlap with a frozen reference list R above fixed thresholds, and 9d an arm-neutral screen of the
note-producing tools before freeze. The candidate rule exists in b98 part 4 §1, but three gaps remain (b103 part 2
§4.1, b101 M2): (1) R is itself engine output, so 9c could in practice fail only the GEN arm, whose tools can
regenerate R; (2) the tool screen has no stated bounded domain; (3) the fallback, if 9c cannot be shown fair, is not
fixed as one text for every cell. This feature writes the rule text that closes those gaps, the planted cases that
test it and the fallback record, so that engineering (census, oracle, fixtures) and the reviewers can produce receipts.
Prose closes nothing: each receipt closes only with its committed artifact and a non-writer PASS (b108).

## Clarifications

### Session 2026-12-10

Autonomous run: every question resolved with the recommended default (reversible research-lead decision).

- Q: Which calibration thresholds may move before freeze, and in which direction? → A: Only k_e, k_n and the coverage
  share, and only upward (fewer false fails), on synthetic calibration before any arm data; the 12-event mismatch
  window, the length-8 coverage floor and the triviality filter are fixed. Every planted positive must still fail after
  a move, so positives are built well above the starting thresholds.
- Q: If Q9R has not passed Q9-1..Q9-3 by registration and the owner has given no words, what happens? → A: Registration
  is blocked; no branch is chosen by default. The fallback applies only through the owner's dated words.
- Q: Does 9c add matches across tracks (a copy split over two song tracks)? → A: No. 9c is per song track; a split
  copy whose parts are each below threshold passes and the split is reported (b98 plant 2).
- Q: What bytes does "frozen by hash" cover? → A: The sha256 of the committed file bytes (LF line endings) of the rule
  file and of the case file, each separately; recorded in status.md and the handoff note.
- Q: Who may compute expected values, and who checks them? → A: The research writer computes them by hand from the
  rule; Q9R (not the writer, blind to arm outcomes) recomputes them independently; any disagreement blocks the PASS.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Engineering builds the Q9 oracle and fixtures from one frozen rule (Priority: P1)

The engineering lead reads one research file that states the Q9 rule completely (reference list, event
representation, matching, filter, thresholds, 9a/9b/9c/9d, bounded domain), with its sha256, and implements the oracle
and the fixtures from it without asking research what a term means.

**Why this priority**: Without a frozen rule the oracle cannot be built and Q9 cannot enter the hashed endpoint.

**Independent Test**: An RT reader who did not write the file lists every term used in the rule and finds each one
defined in the file or in a cited section; the sha256 of the file equals the value recorded in status.md.

**Acceptance Scenarios**:

1. **Given** the rule file, **When** a reader looks up R, event, exact run, near run, mismatch, filter, coverage or
   bounded domain, **Then** each is defined in the file with its numbers.
2. **Given** the recorded sha256, **When** the file is hashed again, **Then** the values match.

### User Story 2 - Planted cases give a known verdict for every rule branch (Priority: P1)

The lead runs the oracle on planted fixtures built from the research case list; each fixture has a hand-computed
expected 9a, 9b, 9c and Q9 value under the primary rule and under the fallback, so a wrong oracle shows up as a
mismatch.

**Why this priority**: Expected values written before any run are the only independent check on the oracle.

**Independent Test**: Every case row names its construction precisely enough that the expected value follows from the
rule alone; each rule branch (9a, 9b, 9c exact, 9c near, 9c coverage, filter, short track, drums, 9d) has at least one
pass case and one fail case.

**Acceptance Scenarios**:

1. **Given** a case row, **When** the rule is applied by hand, **Then** the result equals the row's expected value.
2. **Given** the case list, **When** it is counted by branch, **Then** every branch has at least one pass and one fail.

### User Story 3 - Reference provenance and the census receipt are checkable (Priority: P1)

The Q9 reviewer checks that every reference in R has a producer and was not produced by any frozen note-producing tool
of either arm, and that the engineering census receipt names every reference source.

**Why this priority**: A GEN-produced R makes 9c an arm-differential trap (b98 §1.7, b103 §4.1).

**Independent Test**: The inclusion rule and the check steps for the provenance list and the census receipt are
written with the planted negative (a GEN output labelled "hand-written") and its expected result (list fails).

**Acceptance Scenarios**:

1. **Given** a provenance list where one entry was produced by a frozen GEN tool, **When** the check runs, **Then** the
   list fails.
2. **Given** a census receipt that omits one reference source present in R, **When** the check runs, **Then** it fails.

### User Story 4 - One uniform fallback is fixed before H1 (Priority: P2)

If Q9R cannot pass the calibration, the owner chooses, before registration and before any arm data, the one fallback:
9c descriptive in every cell, 9a and 9b stay in Q. The record text and its refusal rules exist before H1.

**Why this priority**: A fallback chosen after data, or per cell, would bias the endpoint.

**Independent Test**: The record template names exactly two branches, an EST date and time, an exposure field, and
the refusal conditions (per-cell or per-arm scope, date after a pilot send, a third option).

**Acceptance Scenarios**:

1. **Given** a draft record that scopes the fallback to some cells, **When** the registration checklist reads it,
   **Then** it is refused.
2. **Given** a record dated after a pilot send, **When** it is read, **Then** it is refused.

### Edge Cases

- A track with fewer than 8 events cannot fail 9c; a track with 8-15 events can fail only by coverage.
- A trivial-only injected block fails 9b even though 9c passes (b98 plant 1).
- An aliased or truncated reference id is resolved by content hash, not by name (b98 plant 10).
- A tool parameter that is continuous or unbounded (seed) cannot be enumerated: the bounded domain and independent
  collision controls apply, with no exhaustiveness claim.
- 49% coverage passes, 50% fails (union of covered indices, no double counting).
- Drum overlap never fails 9c; it is reported.
- A copy split over two song tracks is judged per track; parts below threshold pass and the split is reported.
- Retrograde, augmented, inverted, retimed or fragmented copies pass 9c and are listed as known limits.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The feature MUST publish one Q9 rule file stating 9a, 9b, 9c and 9d completely (reference list R, event
  representation, exact and near matching, the sliding mismatch rule, the triviality filter, thresholds k_e = 16,
  k_n = 24, coverage >= 50% over runs of length >= 8, short-track and drum rules), consistent with b98 part 4 §1 and
  design v6.5 §8; any departure from b98 is listed with its reason.
- **FR-002**: The rule MUST define R's inclusion rule: only synthetic references built independently of every frozen
  note-producing tool of either arm, each with path, sha256, track index, role, producing build sha, producer
  ("hand-written" or a named non-arm generator) and parameter record; the expected row count is stated.
- **FR-003**: The rule MUST define the bounded domain of the 9d tool screen: exhaustive enumeration where a tool's
  declared parameter space is finite; otherwise a declared bounded domain argued from the tool's own discretisation,
  plus independent collision controls (per-parameter rules in research.md D3); never an exhaustiveness claim for
  continuous or unbounded parameters.
- **FR-004**: The feature MUST define the census receipt check: every source of every R entry appears in the
  engineering census receipt (MG-1145), counts match, and a missing source fails the check.
- **FR-005**: The feature MUST publish a planted case list with, for each case, its construction, the branch it
  tests, and the expected 9a, 9b, 9c and Q9 values under the primary rule and under the fallback; it covers the b85r6
  §5.1 calibration and planted sets, R7's 10 cases (b98 §1.8), the r19-07 Q9 cases (b76) and the b108 planted negatives
  Q9-1..Q9-4.
- **FR-006**: Every rule branch (9a, 9b, 9c exact, 9c near, 9c coverage, triviality filter, short track, drums,
  provenance, census, 9d, fallback record) MUST have at least one pass case and one fail case.
- **FR-007**: The feature MUST fix the calibration protocol for Q9R: disjoint synthetic sets (independent songs >= 100
  including each arm's tool outputs as named strata, common-pattern negatives, planted positives, separate final
  validation), thresholds fixed before scoring, a threshold-move log naming which values may move and in which
  direction (k_e, k_n and the coverage share only upward; mismatch window, length-8 floor and filter fixed), with EST
  time and reason, before any arm data; Q9R is blind to arm outcomes and recomputes every expected value.
- **FR-008**: The feature MUST fix the uniform fallback text (9c descriptive for every cell in both arms; 9a and 9b stay
  in Q; results say "no injection of listed reference material" only) and a record template with exactly two branches,
  an EST date, an exposure field and the refusal conditions; the text is fixed before H1. Without a Q9R PASS or owner
  words, registration is blocked (no default branch).
- **FR-009**: The rule file and the case file MUST each be frozen by sha256, recorded in the feature's status.md and in
  the engineering handoff note; a later change produces a new hash with a dated note and is never made after arm data.
- **FR-010**: Q9 wording MUST never claim originality, copyright clearance or absence of copied material in general.
- **FR-011**: The feature MUST stay outcome-blind (no run output, cells file, MidiGenesis-out folder or rulings file
  read), spend nothing, call no provider, change no product code and edit no frozen or registration-listed file.
- **FR-012**: Engineering needs (census, provenance list generation, oracle, fixtures, enumeration report) MUST be
  written as a handoff note in the feature folder, not implemented.

### Key Entities

- **Reference list R**: frozen list of permitted synthetic references with provenance fields; hashed.
- **Planted case**: a fixture description with construction, branch tested and expected values.
- **Census receipt**: engineering's committed JSON from MG-1145 naming tools, schemas, handler digests and reference
  sources.
- **Fallback record**: the dated record choosing the primary rule (Q9R PASS) or the uniform fallback (owner words).
- **Q9R PASS record**: the blind reviewer's dated verdict on calibration, provenance and enumeration bound.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The rule file and the case file each have a sha256 recorded in status.md, and re-hashing reproduces it.
- **SC-002**: 100% of planted cases carry expected values under both the primary rule and the fallback; 0 cases whose
  expected value needs a judgement not stated in the rule.
- **SC-003**: Every one of the 12 rule branches of FR-006 has >= 1 pass and >= 1 fail case.
- **SC-004**: The fallback text and record template exist in the repository before H1 (commit date before the H1
  hash), with exactly 2 branches.
- **SC-005**: A non-writer Q9R PASS record exists naming the rule and case hashes (owed by the reviewer; tracked as
  blocked until given).
- **SC-006**: The census receipt check, applied to MG-1145's receipt, reports 0 reference sources missing (owed by
  engineering; blocked until the receipt exists).

## Assumptions

- b98 part 4 §1 is the starting rule; design v6.5 §8 adds the GEN-free R and the bounded domain; where they differ,
  v6.5 governs and the difference is listed.
- b108 counts "b85r6's 13 cases"; b85r6 §5.1 lists its cases as sets, so this feature enumerates them case by case and
  records the count it reaches.
- The research files live in a new folder `docs/lab/research-review-audit/agents-1210b/q9-q11/` shared with RP-198 and
  RP-199 (one file per Q), so engineering has one place to read the input files.
- The receipts themselves (provenance list, enumeration report, calibration report, census, Q9R PASS, owner choice)
  are produced by others; this feature writes their rule text and expected values only.
