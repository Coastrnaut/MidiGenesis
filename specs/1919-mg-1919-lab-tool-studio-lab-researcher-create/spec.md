# Feature Specification: Rank-biserial effect size in `studio stats paired`

**Feature Branch**: `feat/g-lab-2`
**Created**: 2026-12-20
**Status**: Draft
**Input**: MG-1919 (lab tool, researcher: create; source CAP-0378). AC-1: `studio stats paired` adds rank_biserial =
(W+ - W-)/(W+ + W-) over non-zero differences with mid-ranks, reported with zeros; null with reason 'no non-zero
differences' when W+ + W- = 0; under the Pratt zero method the field is rank_biserial_pratt. Minimum n comes from the
validation record (CAP-0350 AC3); the parity oracle changes with it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A researcher reads the matched-pairs effect size beside the test (Priority: P1)

A researcher runs `studio stats paired` on a list of paired differences and reads, in the same result, the
matched-pairs rank-biserial correlation next to the p-values and the zero count, so the size and direction of the
effect are reported with the test instead of being computed by hand.

**Why this priority**: a p-value without an effect size is not reportable; this is the whole feature.

**Independent Test**: run the command on hand-checked differences and compare the field with the hand value.

**Acceptance Scenarios**:

1. **Given** differences [0.4, -0.1, 0.7, 0.2, 0.0, 0.5] (default Wilcoxon test, zero method wilcox), **When** the
   command runs, **Then** the result holds `rank_biserial` = 13/15 (W+ = 14, W- = 1 over the five non-zero
   differences) and `zeros` = 1.
2. **Given** differences with tied magnitudes [1, 1, -1, 2], **When** the command runs, **Then** the tied magnitudes get
   the mid-rank 2 and `rank_biserial` = (8 - 2)/(8 + 2) = 0.6.
3. **Given** differences that are all zero, **When** the command runs, **Then** `rank_biserial` is null and the result's
   `reason` is "no non-zero differences".

---

### User Story 2 - Pratt zero handling is named, never silently mixed (Priority: P1)

A researcher who asks for the Pratt zero method (zeros ranked, then dropped) gets the effect size under its own field
name `rank_biserial_pratt`, so a Pratt value can never be read or pooled as the ordinary rank-biserial value.

**Why this priority**: the two values differ whenever a zero is present; a shared name would mislead.

**Independent Test**: run the same differences with zero method pratt and check the field name and value.

**Acceptance Scenarios**:

1. **Given** differences [0.4, -0.1, 0.7, 0.2, 0.0, 0.5] and zero method pratt, **When** the command runs, **Then** the
   result holds `rank_biserial_pratt` = 0.8 (W+ = 18, W- = 2; the zero takes rank 1 and is then dropped) and no
   `rank_biserial` field.
2. **Given** the sign test with zero method pratt, **When** the command runs, **Then** the field is also
   `rank_biserial_pratt`.

---

### User Story 3 - The independent oracle agrees with the product (Priority: P2)

The project's parity checks (the Python reference assembled from stats.py and the independent native stats oracle)
compute the same field, so a wrong product value is caught by a check that does not share the product's code.

**Why this priority**: the owner rule for statistics is that every reported method has an independent check.

**Independent Test**: the three-way parity run includes rank-biserial rows; a planted wrong product value is flagged.

**Acceptance Scenarios**:

1. **Given** the parity cases, **When** the three-way parity check runs, **Then** every `rank_biserial` and
   `rank_biserial_pratt` product value equals the native oracle's value within 1e-12 relative.
2. **Given** a planted wrong `rank_biserial` value in the driver's copy of a product result, **When** the check runs,
   **Then** the native comparison reports it.

### Edge Cases

- No differences at all (empty list or only non-finite entries): the field is null; `reason` stays "no units".
- All differences zero under Pratt: the field `rank_biserial_pratt` is null with reason "no non-zero differences".
- Clustered input: the field is computed over the flattened differences, as the tests are.
- Permutation test: there is no zero method; the field is `rank_biserial` with zeros dropped.
- Pratt with more than 300 non-zero differences already fails the test with `studio.stats.oracle_error`; nothing
  changes there.

## Clarifications

### Session 2026-12-20

- Q: Which tests get the field? → A: All three (wilcoxon, sign, permutation): it describes the differences, not the
  test. Its zero handling follows the request's zero method: pratt gives `rank_biserial_pratt`; wilcox, drop and the
  permutation test (no zero method) give `rank_biserial`.
- Q: Where does the minimum n come from, given that CAP-0350 AC3 (MG-1876) is not built? → A: The command never types a
  minimum. The validated-methods record (scripts/experiments/validated_methods.json) lists no minimum for this
  quantity, so the command enforces none and refuses nothing for a small n; the field is reported for any n >= 1
  non-zero difference. When MG-1876 adds recorded minimums, its sealing check reads them; this command does not change.
  (Lead decision under the standing autonomy rule; reversible.)
- Q: Does adding fields need a new schema version? → A: No. `mg.stats.paired/1` gains optional keys only; every existing
  key keeps its value, so existing readers are unaffected. The committed captures of `cli.r7_stats_paired` are
  re-recorded and differ only by the new key.
- Q: Is the key present when its value is null? → A: Yes; exactly one of the two keys is always present (null when
  not estimable), so readers never confuse a missing key with an omitted computation.
- Q: Is "reported with zeros" a new key? → A: No; the existing `zeros` key of the same result is the zero count.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio stats paired` MUST add `rank_biserial` = (W+ - W-)/(W+ + W-), where W+ and W- are the sums of the
  mid-ranks of the absolute non-zero differences with positive and negative sign, zeros dropped before ranking, when
  the zero method is not pratt.
- **FR-002**: When the zero method is pratt, the command MUST instead add `rank_biserial_pratt`, computed with the zeros
  ranked and then dropped, and MUST NOT add `rank_biserial`.
- **FR-003**: Exactly one of the two keys MUST always be present. When W+ + W- = 0 the field MUST be null; the result's `reason` is "no non-zero differences" when some
  differences exist and all are zero, and "no units" when there are none.
- **FR-004**: The result MUST keep the existing `zeros` count beside the field, and every existing key MUST keep its
  value (schema `mg.stats.paired/1`, optional keys only).
- **FR-005**: The command MUST NOT enforce a typed minimum n; the minimum belongs to the validation record (see
  Clarifications).
- **FR-006**: The Python parity reference (`paired_expected` of tests/r6/runner/test_stats_parity.py) MUST compute the
  same field from stats.py.
- **FR-007**: The independent native stats oracle MUST compute the rank-biserial value with its own code (standard
  library only) and the three-way parity cases MUST compare it on at least one wilcox case with ties and one Pratt case
  with a zero; one planted wrong value MUST be detected.
- **FR-008**: The command's catalog output schema MUST describe both fields.

### Key Entities

- **Paired result**: the `mg.stats.paired/1` object; gains `rank_biserial` or `rank_biserial_pratt` (number or null).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The three hand-checked examples of User Story 1 and the Pratt example of User Story 2 give exactly the
  hand values (13/15, 0.6, null, 0.8).
- **SC-002**: The three-way parity check passes with the new rows and flags the planted value.
- **SC-003**: Every existing key of the re-recorded captures keeps its value (only the new key is added).

## Assumptions

- The rank-biserial formula and mid-rank handling are those of stats.py `rank_biserial` and `_signed_ranks`, except that
  W+ + W- = 0 gives null rather than 0 (the AC's wording).
- No locked CHART metric reads this command (owner decision 325 is untouched).
