# Feature Specification: Token-bound summary over every recorded billed call (MG-3515, extends MG-1153)

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-3515 (predecessor MG-1153). AC-1: `mg_evidence token-bound --check` runs over every recorded billed call; the report gives the number of calls, the smallest margin and the share over the bound. AC-2: a call without usage data is counted and named. Scope: reads stored records only; nothing is sent; run by research on recorded runs.

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: What are the new options called and how does a count mismatch exit? → A: `--summary-out SUMMARY.json` and `--expect-calls N` (a decimal integer, at least 1); a mismatch is refused with exit 7 and code token_bound.call_count, before any file is written (FR-001, FR-002).
- Q: Can --expect-calls be used without --summary-out? → A: Yes; it only adds the completeness refusal, and the MG-1153 report is otherwise unchanged (FR-002, FR-004).
- Q: What schema and form does the summary take? → A: Canonical JSON with schema "mg.token_bound.summary/1", integers only (no fractions), written next to the report, byte-identical across two runs (FR-001, FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One summary for all recorded calls (Priority: P1)

Research exports the usage rows of every recorded billed call of a set of runs and checks them in one go. Besides MG-1153's
per-row report, it needs three numbers it can quote: how many calls were checked, the smallest margin (and which call), and
the share of calls whose billed amount went over the bound. It also needs proof that no call was left out.

**Why this priority**: AC-1.

**Independent Test**: On a planted usage file of 6 calls (4 with usage, 1 of them over the bound; 2 without usage), with the
expected call count given as 6, the summary says 6 calls, 4 compared, 1 over the bound out of 4 (250000 parts per million), the
smallest margin and its call id. The same file with the expected count 7 is refused as incomplete and no summary is written.

**Acceptance Scenarios**:

1. **Given** a usage file with every recorded call and the expected count, **When** the check runs with a summary output, **Then** the summary gives the call count, the smallest margin with its call, and the share over the bound.
2. **Given** an expected count that differs from the rows, **When** the check runs, **Then** it is refused, naming both counts, and writes nothing.

---

### User Story 2 - Calls without usage are named (Priority: P1)

A call whose record has no usage data cannot be compared. It must be counted and listed by id in the summary, not only counted.

**Why this priority**: AC-2.

**Independent Test**: The 2 calls without usage in the planted file are listed by id, in file order, and counted as 2.

### Edge Cases

- No call over the bound: the share is 0 and the check passes as in MG-1153.
- Calls over the bound: the summary is still written, and the check ends with MG-1153's failure exit code (the report is written as before).
- Every call without usage: MG-1153 already refuses this as "none compared"; the summary is still written with 0 compared and every id named, so research sees why.
- Without the summary option the command and its report are byte-identical to MG-1153 (its expected report stays valid).
- Nothing is sent and no provider is called: the inputs are local files only.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): The check MUST be able to write a separate summary with the number of calls (rows), the number compared, the number over the bound, the share over the bound in whole parts per million (rounded down), and the smallest margin with its call id.
- **FR-002** (AC-1): The check MUST accept an expected call count; when it differs from the number of rows, it MUST refuse with an input error naming both numbers and write neither report nor summary.
- **FR-003** (AC-2): The summary MUST count the calls without usage data and list their ids in file order.
- **FR-004**: Without the new options, the command's behaviour, exit codes and report MUST be byte-identical to MG-1153.
- **FR-005**: The summary MUST be written whenever the per-row report is written (pass and fail), and carry the label "scale reference, not tuning" and the report's hash.
- **FR-006**: The command MUST read only the given local files and send nothing; the summary path MUST pass the same forbidden-path refusal as MG-1153's paths (holdout, bin-root, freeze, reserve-build), with nothing opened.

### Key Entities

- **Summary**: calls, compared, over_bound, share_over_bound_ppm, min_margin (margin, call id), no_usage (count, ids), report hash, label.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted 6-call file: calls 6, compared 4, over the bound 1, share 250000 ppm, the smallest margin equals the hand-computed value for its call (test `backlog.mg_3515.ac01_summary_over_recorded_calls`).
- **SC-002**: An expected count of 7 against 6 rows is refused with 0 files written (same test).
- **SC-003**: The 2 calls without usage are named in order and counted (test `backlog.mg_3515.ac02_no_usage_calls_named`).
- **SC-004**: The MG-1153 tests still pass unchanged (rerun `^evidence\.r8_token_bound`).

## Assumptions

- Research builds the usage file from the stored records with the existing writer (MG-1330 cache-write columns); MG-3515 does not read run folders itself.
- "Over the bound" means MG-1153's bound failure: the billed amount B_ue is above the estimate E (negative margin).
