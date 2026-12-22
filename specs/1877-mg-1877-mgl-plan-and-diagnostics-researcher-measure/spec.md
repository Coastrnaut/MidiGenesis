# Feature Specification: Set sizes beside set-versus-set results (MG-1877)

**Feature Branch**: `feat/r7-g049-mgl`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1877 (source CAP-0351, actor researcher, artifact MGL plan and diagnostics). Two acceptance criteria remain
after the full review:

- AC-2: "Use the taxonomy's turn rule: a code with its locator present at turn N and absent at turn N+1, or at the
  accepted stage, is removed; with no next turn it is no_next_turn, not fixed. The open part is the product keeping every
  turn's diagnostics in the run record. Counts stay observational; past MG-286 cells keep only final errors."
- AC-4: "A set-versus-set comparison in the product states the n of each set beside its result. Test
  cli.compare_states_n [fail: The comparison prints a result without n.]"

## Scope

- **AC-2, already met**: benchmark run records keep every turn with its full diagnostic list (MG-1255, MG-3103:
  `turns[]` with `diagnostics` and `diagnostic_count`; a cut or broken list is refused by the reader), and the turn rule
  (removed / kept / no_next_turn, the accepted stage counting as the next turn) is the MGL error taxonomy's (MG-739,
  MG-913). Past MG-286 cells are not rewritten. This feature records that evidence and builds nothing for it.
- **Proposed split (not built)**: the taxonomy reading benchmark `turns[]` directly (today it reads the corpus loader's
  records); it stands alone and touches the analysis corpus reader.
- **Built: AC-4.** The product's set-versus-set comparison is `studio stats association` with method `auc` or `cliff`
  over two sets (`high`, `low`). Today it prints the estimate without the size of either set.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended option, recorded as a reversible lead decision.

- Q: Where do the set sizes appear? → A: In the command's result document (the studio commands print JSON only), as `n_high` and `n_low` next to `estimate`; the published catalog schema is left as it is (it lists a subset of keys, and `estimate` is outside it too), so the catalog, the interface index and the recorded help captures do not change.
- Q: What does the test check to show that a result printed without n is caught? → A: It runs the real command, then applies the same check to a copy of the output with the two counts removed; that copy must fail.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each set's n beside a set-versus-set result (Priority: P1)

A researcher compares two sets of scores (for example songs rated high against songs rated low) and reads an AUC or
Cliff's delta. Without the size of each set the estimate cannot be judged: 0.8 from 3 against 2 values means little.

**Why this priority**: a comparison result without n invites over-reading; the acceptance names this failure.

**Independent Test**: run the comparison on two sets of known sizes and read the output.

**Acceptance Scenarios**:

1. **Given** high with 5 values and low with 3, **When** the AUC comparison runs, **Then** the result shows the
   estimate with n_high 5 and n_low 3 beside it.
2. **Given** the same sets, **When** Cliff's delta runs, **Then** the same two counts appear.
3. **Given** sets holding entries that are dropped as not numeric, **When** the comparison runs, **Then** each n counts
   the values actually used, not the entries given.
4. **Given** an empty set, **When** the comparison runs, **Then** the estimate is undefined (as today) and that set's n
   is 0.

### Edge Cases

- The per-song form (`songs`: known groups) already reports its own per-group structure; it is unchanged.
- Correlation methods (spearman, kendall) already state `n` (pairs); unchanged.
- The stats parity oracle produces the same two counts, so parity holds.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The AUC and Cliff's delta comparisons over two sets MUST print `n_high` and `n_low`, the number of values
  of each set that entered the estimate, beside the estimate.
- **FR-002**: The counts MUST equal the values used after non-numeric entries are dropped.
- **FR-003**: Every other method and the per-song form MUST print exactly what they print today.
- **FR-004**: The stats parity oracle MUST produce the same keys, so the C++ and reference outputs still match.
- **FR-006**: The command's catalog entry MUST stay byte-identical (no catalog or interface-index change).
- **FR-005**: Test `cli.compare_states_n` MUST exist and pass, and MUST fail on a result printed without n (planted:
  output with the counts removed).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 set-versus-set methods state both set sizes beside the result.
- **SC-002**: The planted output without n is caught by the test (1 of 1).
- **SC-003**: 0 changed outputs for the other association methods.

## Assumptions

- Offline, no provider call, 0 USD. `studio stats` is a shared studio command (slot 3 owns the studio area): the
  change is two output keys in one branch, named in the report.
