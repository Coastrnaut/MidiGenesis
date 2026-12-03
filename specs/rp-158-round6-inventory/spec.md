# Feature Specification: RP-158 Round 6 inventory (paper claims vs software vs gaps)

**Feature Branch**: `claude/research-round6-plan-582249` (research ledger feature RP-158 in `docs/lab/round6/ledger.json`; no new branch)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-158 Round 6 inventory (research side, read-only on product code). Build docs/lab/round6/inventory.md: for every claim C01..C20 and each reason R1..R4, list (a) what the paper says the system does or should measure, (b) what the code actually does citing file:line, (c) the gap, (d) the unmeasured quantity or untested comparison named by the reviews and red teams, (e) gap type software-missing / experiment-missing / both / none, (f) whether a pending Round 5 feature closes it. Roll up cross-cutting gaps and candidate Round 6 work per pillar P1-P5. No product changes, no builds, no provider calls, no participant study, no listening claims."

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner question needed; all are reversible document choices).

- Q: Should the 80 rows be one table or one table per claim? → A: One table per claim (four rows each) under a claim
  heading, plus a machine-checkable per-pillar count table in the roll-up.
- Q: When does a Round 5 feature count as closing a gap? → A: "full" only when its acceptance text measures or builds
  exactly the missing item; otherwise "partial" with one phrase saying what remains; pending features are "planned".
- Q: Which reviewer findings must appear in rows (SC-005)? → A: Every red-team reason whose verdict is not "stands" and
  whose finding concerns the software or the paper's own experiments, plus latest-review findings that name a missing
  measurement or test of the system; literature-only findings are tagged literature-only and not counted as gaps.
- Q: Does a capability reachable only from a test or a lab script (not CLI, MCP or GUI) count as present? → A: No; it is
  software-missing (reachability), with the location of the existing function cited.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Round 6 planner finds every paper-vs-software gap (Priority: P1)

The Round 6 planner (RP-159..RP-162) opens the inventory and, for any claim and reason of the paper, sees in one row what
the paper says, what the software does (with a source location), the gap, the unmeasured quantity named by reviewers or
red teams, and whether the gap is software-missing, experiment-missing or both.

**Why this priority**: the grand plan and the Round 6 feature proposals are derived from this table; a missed gap means a
missing feature or experiment.

**Independent Test**: pick any claim CXX and reason RY; the inventory has exactly one row for CXX-RY with all six columns
filled, and every cited source location exists and shows what the row says.

**Acceptance Scenarios**:

1. **Given** the 20 claims with four reasons each, **When** the planner reads the inventory, **Then** it finds 80 reason
   rows (C04-R4 included, marked blocked where the paper says so) and one claim-level block per claim.
2. **Given** a row that says the code does something, **When** the planner opens the cited `path:line`, **Then** the cited
   line exists in the inventory's pinned revision and supports the statement.
3. **Given** a gap named in a review or red-team file, **When** the planner searches the inventory for it, **Then** the row
   names that file as the source of the unmeasured quantity.

---

### User Story 2 - Engineering sees what Round 5 already covers (Priority: P2)

The engineering lead reads which gaps a pending Round 5 feature (MG-612..MG-643) will close or partly close, so Round 6
does not duplicate Round 5.

**Why this priority**: avoids duplicated or conflicting features across rounds.

**Independent Test**: every row has a Round 5 column with either an MG ID from `docs/round5/round5-plan.md` or "-".

**Acceptance Scenarios**:

1. **Given** a row whose gap a Round 5 feature addresses, **When** the lead reads it, **Then** the MG ID is named and the
   row says whether the closure is full or partial.

---

### User Story 3 - Research lead sees the cross-cutting picture (Priority: P3)

The research lead reads a roll-up: counts of gap types per pillar, cross-cutting gaps (e.g. no language-model arm in any
confirmatory experiment, no cross-machine test), and candidate Round 6 work ideas per pillar, each with its falsifying
result.

**Why this priority**: it seeds the themes of the grand plan.

**Independent Test**: the roll-up lists per-pillar counts that equal the counts in the rows, and each candidate idea names
the claim(s) it serves and what result would falsify the hypothesis.

**Acceptance Scenarios**:

1. **Given** the rows, **When** the counts are recomputed from the table, **Then** they match the roll-up.

### Edge Cases

- A reason the paper marks blocked or conceded (e.g. C04-R4): the row still exists, says so, and lists the experiment
  that would unblock it.
- A capability that exists only as a library function and is not reachable from CLI, MCP or GUI: the row says so and the
  gap type is software-missing (reachability), not none.
- A capability that exists and works but was never measured: experiment-missing.
- A cited location that moves on `main` after the inventory's pinned revision: the inventory records its pinned revision
  so the citation stays checkable.
- A reviewer finding that is about literature only (not about the software): recorded as "literature-only" and excluded
  from the gap counts.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The inventory MUST contain one row per reason for all claims C01..C20 (80 rows) and one claim-level block
  per claim.
- **FR-002**: Each row MUST state (a) what the paper says, (b) what the software does with at least one source location
  `path:line` (or "not found" with the search used), (c) the gap, (d) the unmeasured quantity or untested comparison with
  the review or red-team file that names it (or "none named"), (e) the gap type from {software-missing,
  experiment-missing, both, none, literature-only}, (f) the Round 5 MG ID with "full" or "partial" (as defined in
  Clarifications), or "-".
- **FR-003**: The inventory MUST record the repository revision its source locations refer to.
- **FR-004**: The inventory MUST include a roll-up per pillar P1..P5 with gap-type counts that match the rows.
- **FR-005**: The inventory MUST list cross-cutting gaps that span pillars, each with the claims it affects.
- **FR-006**: The inventory MUST list candidate Round 6 work per pillar, each marked software or experiment, naming the
  claims served and the result that would falsify its hypothesis. Candidates are ideas, not commitments.
- **FR-007**: The inventory MUST NOT state or imply musical quality, listening results or human-participant evidence;
  metrics are described as diagnostics.
- **FR-008**: Producing the inventory MUST NOT change product code, build files, tests, MG specs, the engineering ledger
  or MG IDs, and MUST NOT make provider calls or builds.
- **FR-009**: The inventory MUST pass the repository's quality-gate scan (`python -I scripts/quality_gate.py scan`)
  before it is committed.
- **FR-010**: A sample of at least 20 cited source locations (at least one per claim) MUST be re-checked by the lead
  against the pinned revision before commit; any mismatch is fixed.

### Key Entities

- **Claim**: C01..C20 with revised wording and pillar (P1..P5).
- **Reason row**: claim, reason id, paper statement, software statement and locations, gap, unmeasured quantity and its
  source file, gap type, Round 5 coverage.
- **Cross-cutting gap**: description, affected claims, type.
- **Candidate work item**: pillar, kind (software / experiment), claims served, hypothesis, falsifying result.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 80 of 80 reason rows and 20 of 20 claim blocks are present.
- **SC-002**: 100% of rows have all six columns filled (no empty cell).
- **SC-003**: At least 20 spot-checked source locations, covering all 20 claims, match the pinned revision with zero
  unresolved mismatches.
- **SC-004**: Roll-up counts equal the counts recomputed from the rows for every pillar.
- **SC-005**: Every gap explicitly named in the latest review and red-team files' "what would change the verdict" or
  equivalent fields that concerns the software appears in at least one row.
- **SC-006**: The quality-gate scan reports no finding for the new files.

## Assumptions

- The pinned revision is the branch base `089194fa` (research/paper line); source locations refer to it.
- "Latest review" means the highest-numbered `review-round*-CXX.json` plus any grouped review or re-review file that
  includes CXX; red-team files are `redteam-CXX.json`.
- Round 5 status is read from `.autonomy/ledger.json` on `origin/main` (4 of 32 passed on 2026-12-03); pending features
  are credited only for what their scope and acceptance say, marked "planned", not "done".
- The inventory is a research document; it is not a quality judgement and not a commitment for Round 6. Round 6 stays
  backlog until the owner starts it.
- Gathering is split across read-only helpers per pillar; the lead assembles, de-duplicates and spot-checks.
