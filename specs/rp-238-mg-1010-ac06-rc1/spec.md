# Feature Specification: MG-1010 AC06 RC1 cost-baseline receipt, post-X06 (RP-238)

**Feature Directory**: `specs/rp-238-mg-1010-ac06-rc1`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-238 (P3; bound 2026-12-10 from alloc-research.md, owner 18:05 EST "Draft and bind
tonight"; steer.md 844e3741f §5 item 6, CR-04; b146 M1). Acceptance (verbatim): "Receipt with file sha256 per figure; 0
P-line or optimised-build values; non-writer PASS". Predecessors: X06, RP-192. Engineering source: R8F06-AC06 in
`docs/lab/engineering/rounds/round8/round8-master-plan.md` on `round8/integ` ("Cost baseline": read authorized RC1
spend and attempt summaries after closeout; per-attempt and per-success distribution with retries; no new transport
and no access to the restricted holdout; a missing charge is treated as uncertain; evidence is source references and
assumptions). steer §5 item 6 moves MG-1010's AC06 to "a post-X06 research receipt".

## Context

MG-1010 (engineering baselines) keeps AC04; its cost baseline (AC06) becomes this research receipt, written only after
X06 from released files. For each RC1 entry that spent money it states what the provider billed and what the spend
ledger booked, per attempt and per success, with retries, each figure tied to the file it came from by sha256. Runs on
any build other than the RC1 frozen build (the P lines and the optimised reserve build) are excluded, and figures are
never pooled across entries.

Now, before X06, the feature writes only the outcome-blind part: definitions, the receipt layout, the source rules and
the review rule. No spend figure, cells file, lane log or run output is read now.

**Terms used in this spec**

- **RC1 entry**: a row of the RP-192 closeout record that is an RC1 line (registered entries, supplement blocks and
  RC1 paid lines) on the RC1 frozen build. Rows RP-192 marks "not RC1, never pooled" are not RC1 entries.
- **Frozen build**: the build id RP-192 records for RC1 (the registered evidence build).
- **P-line value**: any figure from the post-RC1 lines named P1-a, P1-b, P2, P3 or P5 in manuscript Section 6.4 (as
  listed in RP-192's rows).
- **Optimised-build value**: any figure from a run on the optimised reserve build (a build id other than the frozen
  build).
- **Billed**: the amount the provider charged for an entry's requests, read from a released provider usage or billing
  export. If no such export covers the entry, the billed figure is "uncertain" (never estimated).
- **Booked**: the amount the project's spend ledger recorded for the entry: the worst-case booking at request time and
  the reconciled booking after correction, each from a released ledger file.
- **Attempt**: one request cycle of a cell; a rerun of the same cell on another key after a spend refusal is attempt 2
  of the same cell (CLAUDE.md key rules). **Retry**: every attempt of a cell after its first; retries = attempts
  minus cells attempted. **Success**: an attempt whose cell is evaluable in RP-192's terms.
- **Released file**: a file made available under the per-entry release after X06, with a path and sha256.
- **Never pooled**: no figure combines two entries; there is no cross-entry total, mean or median.
- **Non-writer PASS**: a reviewer who wrote no part of the receipt checks every figure against its cited file and
  sha256 and writes PASS or the failing rows.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: Which figures go in each row? → A: Attempts, retries, successes, billed (per attempt: count, minimum, median,
  maximum; per success: billed divided by successes), booked worst-case and booked reconciled, and the billed minus
  reconciled difference, all per entry.
- Q: What if billed cannot be matched to one entry (a shared key in one period)? → A: The billed cell is "uncertain:
  shared key" with the period and key named; no split by estimate.
- Q: How are zero-token refusals shown? → A: As attempts with billed 0 and their worst-case booking, flagged
  "operational, not a study failure", with the reconciled booking beside it.
- Q: Is a total across entries allowed for a ledger check? → A: No; the receipt stays per entry (never pooled).
  Reconciliation against account totals belongs to RP-192's closeout, not to this receipt.
- Q: Who is the non-writer reviewer? → A: A research agent or person who wrote none of the filled receipt, named in
  the receipt with the date EST.
- Q: In what unit and precision are figures written? → A: USD with the precision of the source file (micro-USD, 6
  decimals, where the ledger uses it); no rounding beyond the source; a median of an even count is the mean of the two
  middle values, written to 6 decimals.
- Q: May billed be computed from logged token counts and a price table when no export exists? → A: No. The receipt
  reads billed only from a provider export; a token-based figure may appear only in a separate "estimate" note column,
  labelled as an estimate with the price table's file and sha256, and is never used as billed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Receipt layout and rules fixed before X06 (Priority: P1)

**Why this priority**: the rules for which files count and which rows are excluded must be fixed before any figure is
seen, so the receipt cannot be shaped by results.

**Independent Test**: The receipt file has the definitions, the source rules, the exclusion rules, an empty per-entry
table with its columns, and the review section, and contains no figure.

**Acceptance Scenarios**:

1. **Given** the receipt file now, **Then** every figure cell is empty and the text says "filled after X06".
2. **Given** the exclusion rules, **Then** P-line and optimised-build rows are named as excluded by rule, not by
   figure.

### User Story 2 - Filled receipt after X06 (Priority: P2)

**Independent Test**: Every figure cell names a released file path and its sha256 (or "uncertain" with a reason); the
reviewer section says PASS.

**Acceptance Scenarios**:

1. **Given** a filled row, **Then** each figure has a file path and sha256, and re-reading that file gives the same
   figure.
2. **Given** a run on a build other than the frozen build, **Then** it has no row and no figure in the receipt.
3. **Given** a missing billing export, **Then** the billed cell reads "uncertain" with the reason, and the row still
   shows booked figures.

### Edge Cases

- E43 and E63 are not run (holdout sealed): their rows say "not run, no spend"; the holdout is never opened.
- An entry with no paid requests (offline entries): one row with "no paid requests" and no figures.
- A refused cell rerun on a later key: both attempts in the same row; the attempt-1 log is cited too.
- A released file that changes after citing (sha256 differs): the figure is void until re-read; the reviewer fails it.
- A row whose build id RP-192 gives as "unknown": listed with "build unknown, not filled" and no figures, since
  the frozen-build rule cannot be checked.
- A figure only in a lane log result field or a cells file: not read before X06; after X06 only from the released file.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The receipt MUST be one research file, `docs/lab/research-review-audit/after-t6/rp238-rc1-cost-receipt.md`,
  with a fixed part (sections before the table) committed by the research lead before X06.
- **FR-002**: Rows MUST be the RC1 entries of RP-192's closeout record, one row per entry, in RP-192's order.
- **FR-003**: Each figure MUST cite a released file by repository or release path and sha256; a figure without one is
  not written.
- **FR-004**: P-line and optimised-build values MUST NOT appear; the check is by build id per source file.
- **FR-005**: No figure MAY combine two entries (never pooled).
- **FR-006**: A missing or shared billing source MUST give "uncertain" with its reason, never an estimate.
- **FR-007**: Outcome blind until X06: no spend ledger, cells file, lane-log result field, MidiGenesis-out content,
  rulings-2026-12-10.md, run output or holdout path is read while writing the fixed part.
- **FR-008**: A non-writer reviewer MUST check every figure against its file and sha256 and record PASS or the failing
  rows, with name and date EST.
- **FR-009**: The fixed part MUST NOT be edited after its commit; changes are dated deviation notes under it.
- **FR-010**: No money, provider call, key use, build or binary is used by this feature.
- **FR-011**: Figures MUST be in USD at the source precision (6 decimals for micro-USD sources) with no further
  rounding; token-based estimates appear only in the labelled estimate column.

### Key Entities

- **Receipt row**: entry id, build id, attempts, retries, successes, billed per attempt (count, min, median, max),
  billed per success, booked worst-case, booked reconciled, billed minus reconciled, source files with sha256, notes.
- **Review record**: reviewer, date EST, rows checked, result (PASS or failing rows).

## Success Criteria *(mandatory)*

- **SC-001**: 0 figures in the receipt before X06.
- **SC-002**: After the fill, 100% of figures cite a file and sha256 or say "uncertain" with a reason.
- **SC-003**: 0 P-line or optimised-build values; 0 cross-entry figures.
- **SC-004**: Non-writer review result PASS.

## Assumptions

- RP-192's closeout record supplies the row list and build ids; until it exists the table has no rows.
- Released files include the provider usage or billing exports and the spend-ledger files for RC1; if they are not
  released, the billed or booked cells are "uncertain".
- Times EST.
