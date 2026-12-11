# Feature Specification: Coverage index research rows (RP-209, CR-11)

**Feature Directory**: `specs/rp-209-coverage-index-research-rows`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-209 (P1; bound 2026-12-10 from alloc-research.md, owner 18:05 EST "Draft and bind tonight";
steer.md 844e3741f §7 "Scope reconciliation" and §10 "Scope: coverage index; residual allocation (decision 8)").
Description block: `docs/lab/research-review-audit/agents-1210b/b147-specify-inputs.md` (RP-209). Starting rows:
`docs/lab/research-review-audit/agents-1210b/b104-coverage-rows.tsv` and `b104-make-tsv.py` (922ac9de4). Lead check:
`governance.coverage_index_counts` (4a617437b, branch chore/cr19-living-backlog). Cross-review: b148 A2-4.

## Context

Steer §7 sets one living coverage index, `docs/lab/engineering/backlog/coverage-index.tsv`, written only by the lead, in
11 columns, with a governance check on its counts: 281 primary entries (64 + 10 + 26 + 40 + 7 + 102 + 32) and 50
red-team lines (48 scored plus 2 notes). Research supplies its rows as text; it never commits to the index.

Today the lead's index on chore/cr19-living-backlog is byte-identical to b104 (sha256 c1a75fea...): 323 rows in three
families (R19- 40, REG: 102, RP- 181), and the check is registered with ROWS=323 R19=40 REG=102 RP=181. Since then the
research ledger grew by 51 ids (RP-188..RP-238), RP-190 was allocated (REG:L-07 said "not allocated"), RP-194 took over
the research side of R19-37, and the 50 red-team lines are in no family of the index. b148 A2-4 asked which family holds
them.

This feature delivers research's row text for the next index revision: refreshed rows, rows for the new research ids,
the 50 red-team lines, a count reconciliation against steer §7, and research's disposition on each §7 residual.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: How are the 50 red-team lines carried, given the check knows only R19-, REG: and RP-? → A: As a fourth family
  with source ids `RT:<origin>-<row>` (origin b101, b82, b89 or note), one row per line, canonical RP-196; research asks
  the lead to add the family and its count (50) to the check. Research does not edit the check.
- Q: What does "counts match steer §7" mean for research's part? → A: Research's families of the 281 are R19 (40) and
  REG (102), which the index already holds; the other 139 (64 + 10 + 26 + 7 + 32) are families the lead owns. Research
  states this split and the RP rows (ledger, outside the 281) separately, so the lead's check can be set to 281 + 50
  plus the RP family, or the gap stated.
- Q: Which form does research's text take? → A: One TSV of delta rows in the index's exact 11-column header (refreshed
  rows replace by source id; new rows append), plus one record with counts and dispositions. The lead merges them.
- Q: How are the new RP rows written? → A: By the same rule b104 used for RP rows (b104-make-tsv.py `build_rp`), applied
  to the current research ledger, so they are reproducible.
- Q: Where do the residual dispositions go? → A: In the record, one row per §7 residual (8 + 6 + 5 = 19): agree or amend,
  with a reason; "beside the lead's rows" means the lead copies them next to its residual rows before the allocation
  window.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Delta rows the lead can merge (Priority: P1)

**Independent Test**: Every row of the delta file has 11 fields, a unique source id, a disposition code from the
index's code set, and either replaces an existing index row by id or adds a new id.

**Acceptance Scenarios**:

1. **Given** the lead's index (c1a75fea), **When** the delta is applied, **Then** REG:L-07 and R19-37 are replaced, 51
   RP rows (RP-188..RP-238) and 50 RT rows are added, and no source id repeats.
2. **Given** the merged result, **Then** the family counts are R19 40, REG 102, RP 232, RT 50 (424 rows).
3. **Given** the delta, **Then** research has made 0 commits and 0 edits to `coverage-index.tsv` or the check.

### User Story 2 - Count reconciliation with steer §7 (Priority: P1)

**Independent Test**: The record states how 281 + 50 maps to families, which part is research's, and the check
arguments the lead needs.

**Acceptance Scenarios**:

1. **Given** steer §7's 281 = 64 + 10 + 26 + 40 + 7 + 102 + 32, **Then** the record names R19 = 40 and REG = 102 as
   research's, and the other 139 as the lead's families not yet in the index.
2. **Given** the 50 red-team lines, **Then** the record lists them by origin (32 b101, 10 b82, 6 b89, 2 notes).

### User Story 3 - Residual dispositions (Priority: P2)

**Independent Test**: 19 rows, each with agree or amend and a reason.

**Acceptance Scenarios**:

1. **Given** steer §7's three residual tables, **Then** each residual has one research disposition row.

### Edge Cases

- The ledger gains more ids before the lead merges: the delta is regenerated with the same rule and the counts updated.
- A red-team line belongs to two groups in b103 (for example M1, M8, M12 share evidence): each line still gets its own
  row.
- A residual's home MG id is PARKED: research says so in its disposition.
- The lead keeps the three-family check: research records the gap (281 + 50 not checked) as an open item, not as PASS.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The delta MUST be `docs/lab/research-review-audit/rp-209/research-rows-delta.tsv` with the index's exact
  11-column header.
- **FR-002**: The delta MUST replace REG:L-07 (RP-190 allocated) and R19-37 (MG-1099 plus RP-194's record-survival
  review) and add one row per research ledger id not in the index.
- **FR-003**: The delta MUST add 50 red-team rows `RT:<origin>-<row>` (32 b101, 10 b82, 6 b89, 2 notes) with canonical
  RP-196 and the closure evidence of b103 part 1 §3.2 as acceptance.
- **FR-004**: Every row MUST have 11 fields, a unique source id, a requirement of at most 12 words, and a disposition
  code from the index code set (VFY A AC F N RP B D S RT).
- **FR-005**: The record `docs/lab/research-review-audit/rp-209/record.md` MUST give: the base index sha, counts before
  and after the delta per family, the 281 + 50 mapping, the check arguments the lead would set, and the open items.
- **FR-006**: The record MUST give one disposition (agree / amend, with reason) per §7 residual: 8 need-a-feature,
  6 AC-closed, 5 deferred.
- **FR-010**: The dispositions MUST be delivered to the lead (handoff) before the allocation window of steer §10
  (decision 8) opens; a disposition given later is marked late and still recorded.
- **FR-007**: Research MUST NOT commit to or edit `coverage-index.tsv`, the check, tools/**, tests/** or b104's files;
  lead asks go to `specs/rp-209-coverage-index-research-rows/handoff.md`.
- **FR-008**: The new RP rows MUST be generated by b104's RP rule on the current ledger, with the command recorded.
- **FR-009**: Outcome blind; holdout pruned; no money, build, token or ctest.

### Key Entities

- **Index row**: the 11 columns of steer §7.
- **Family**: R19, REG, RP, RT (proposed); count.
- **Residual disposition**: residual, §7 table, home, research view (agree / amend), reason.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of research ledger ids have a row after the merge (232 of 232 at ledger 28f76ee28; recounted if the
  ledger grows).
- **SC-002**: 50 of 50 red-team lines have a row.
- **SC-003**: 0 duplicate source ids and 0 rows with other than 11 fields in base plus delta.
- **SC-004**: 19 of 19 residuals have a research disposition.
- **SC-005**: 0 research commits to `coverage-index.tsv`.
- **SC-006**: The lead's count check passes on the merged file with the arguments the record gives (lead-run; blocked
  until the lead merges).

## Assumptions

- The lead's index stays at c1a75fea until it merges the delta.
- Steer.md 844e3741f §7 is the count authority.
- Times EST.
