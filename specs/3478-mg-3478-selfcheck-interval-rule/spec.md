# Feature Specification: The result check wants an interval only where one exists

**Feature Branch**: `feat/mg-3453-3487-small`

**Created**: 2026-12-18

**Status**: Planned

**Input**: User description: "MG-3478: the post-run result check asks every result for a primary interval and a
minimum detectable effect (MDE); census, check and by-construction entries have none. AC-1: a result whose weight is
census, check or by_construction passes without interval and MDE. AC-2: any other weight without them still fails and
is named. AC-3: verdicts on stored run folders are printed before and after; stored files are unchanged."

## Clarifications

### Session 2026-12-18

Answered with documented, reversible defaults (agent; no questions asked).

- Q: Where does the check read the weight? → A: From the result file's own `weight` field. The result registry already
  checks that this field equals the frozen entry's weight, so the two cannot disagree on a valid run.
- Q: Which weights are exempt? → A: Exactly `census`, `check` and `by_construction`, the three weights the claim-table
  rules name as never moving a claim status. `reanalysis` and `contrast` still need both values.
- Q: Does an exempt result that does carry an interval or MDE still pass? → A: Yes. The rule only drops a demand; it
  never refuses extra fields.
- Q: What about a result with no weight field? → A: It is treated like a contrast entry and still needs both values
  (the conservative reading).
- Q: How are the before and after verdicts taken without writing stored files? → A: "Before" is the
  `results_complete` line already in each stored `selfcheck.json`. "After" comes from the new check run on a copy of
  each run folder in a temporary folder; the stored folders are only read and hashed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A verification entry passes the post-run check (Priority: P1)

A researcher runs a census, check or by-construction entry. Its result has an outcome and a primary estimate but, by
design, no confidence interval and no MDE. The post-run self-check reports the results as complete.

**Why this priority**: today 11 of the 48 stored offline self-check records fail only for this reason, so a correct
run looks broken.

**Independent Test**: run the self-check on a planted run folder holding one check-weight result without an interval.

**Acceptance Scenarios**:

1. **Given** a result with weight `check`, `census` or `by_construction` and no interval or MDE, **When** the
   post-run check runs, **Then** `results_complete` passes.
2. **Given** a result with weight `contrast` (or no weight) and no interval, **When** the check runs, **Then**
   `results_complete` fails with "<entry>: result without interval".
3. **Given** a contrast result with an interval but no MDE, **When** the check runs, **Then** it fails with
   "<entry>: result without MDE".

### User Story 2 - Stored verdicts are shown, not rewritten (Priority: P2)

The maintainer sees which stored run folders change verdict, and no stored file is touched.

**Independent Test**: run the self-check read-only over the stored offline run folders before and after the change and
compare the printed verdicts; compare the hashes of the stored files before and after.

**Acceptance Scenarios**:

1. **Given** the 48 stored offline run folders, **When** the old and new checks run, **Then** a before/after table of
   `results_complete` verdicts is written to the feature's evidence, and every stored file's hash is unchanged.

### Edge Cases

- `not_run` and `not_estimable` results: unchanged (they need a reason, not an interval).
- A missing result file or a missing outcome still fails, whatever the weight.
- A weight with an unknown value is treated as non-exempt.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A result whose weight is `census`, `check` or `by_construction` is not required to carry a primary
  interval or an MDE.
- **FR-002**: Every other result, including one without a weight, still fails when either is missing, and the failure
  names the entry and the missing value, exactly as today.
- **FR-003**: The other rules of the result check (no summary, no result file, no outcome, a not_run or not_estimable
  result without a reason) are unchanged.
- **FR-004**: The before/after verdicts on the stored offline run folders are recorded in the feature's evidence:
  "before" from each stored self-check record, "after" from the new check on a temporary copy; no stored file is
  written.

## Success Criteria *(mandatory)*

- **SC-001**: On planted runs, 3 of 3 exempt weights pass without interval and MDE, and 100% of planted non-exempt
  results without them fail with the entry named.
- **SC-002**: Of the 11 stored records that fail only with "result without interval", every one whose result weight is
  exempt passes after the change; no stored record that passed before fails after.
- **SC-003**: 0 stored files change (hashes before and after are equal).

## Assumptions

- The result file's weight equals the frozen entry's weight (checked elsewhere by the results registry).
- This changes no number or output in Music's lane: it touches only the evidence tool's run self-check.
