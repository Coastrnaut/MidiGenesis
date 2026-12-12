# Feature Specification: Metric relations: accent_alignment fix and declaration check

**Feature Branch**: `round8/mg-1054-1058-findings` (group G13; spec folder
`specs/1058-mg-1058-metric-relations-accent-alignment-fix`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1058 (Round 8, handle F13-d, group G13, wave 3, start WIN). Plan entry "MG-1058 — F13-d" in
`docs/lab/engineering/rounds/round8/round8-plan.md`. Fold-register row 46: REV-12 item 4 (R12 =
`docs/lab/research-review-audit/rev12-construct-checks.md` on `origin/research/paper`, §3.4 failure mode 4 and §3.5),
"E41 accent_alignment cell (gap > 17.8) and progressive_trance zero-weight syncopation refused", approved. Port-rule
fixtures A1/A3 also in P06 (`mg1106-port-rules-goldens.md` at 3c4062bd6). Predecessor MG-1054. **Timing rule**: the
relation table is frozen by its sha256 in the E41 entry, so specify..analyze run now and implement waits until the E41
run is done and its quiet window has closed (lead message); RC1 reports keep the old cell as run and disclose it.
Successor MG-1104 (composite names) waits on this feature.

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is the recommended reversible default (no blocking questions).

- Q: Is the corrected cell a new reason key or an edit of `mg287_vel_acc`? → A: A new reason key
  `mg287_vel_acc_toward_half` (known-change, direction text "does not move away from 0.5"); `mg287_vel_acc` stays in
  the dictionary for the other rows that use it, so only the accent_alignment row changes.
- Q: Does any other row use the same wrong cell? → A: The declaration check computes the change on the A1 fixture for
  every row that names `mg287_vel_acc`; any row that also breaks is reported in the analyze step and fixed in this
  feature only if its own hand values exist, otherwise listed as a follow-up for research.
- Q: Is the zero-weight target fixed by removing the target or adding a weight? → A: Removing the target: it never
  contributed, so composites stay identical; adding weight would change every progressive_trance composite.
- Q: Where do the planted relation fixtures live? → A: In the existing relation declaration check source, built in
  memory (no new data file), with their hand values from R12 §3.5 copied verbatim and the source cited.
- Q: Who writes the E41 deviation note? → A: The lead, in the E41 entry's deviation file after the window closes; this
  feature's implement step prints the old and new table sha256 for that note and changes no registered E41 file.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The accent_alignment velocity relation states what the formula does (Priority: P1)

A researcher reads the relation declarations to know what a metamorphic test should expect. Today the cell for
`rhythm.accent_alignment` under velocity x0.82 says "invariant within 0.05", but the formula changes by
0.18 x |d| / 64, which exceeds 0.05 whenever the on/off-beat mean velocity gap |d| exceeds 17.8. The declaration
must match the formula.

**Why this priority**: E41 reads relation verdicts against these declarations; a wrong prior makes a correct metric
look broken (REV-12 item 4).

**Independent Test**: compute accent_alignment on fixtures A1, A1 x0.82 (round half up and truncated), A3 and A4 and
compare with the hand values; check that the new declaration holds on each and the old one fails on A1.

**Acceptance Scenarios**:

1. **Given** fixture A1 (Lead, 64 eighths C4, on-beat velocity 92, off-beat 68), **When** accent_alignment is
   computed, **Then** it equals 0.875; after velocity x0.82 (75/56) it equals 0.796875 (change 0.078 > 0.05) and
   (75/55) 0.8125.
2. **Given** the new declaration for the pair (accent_alignment, velocity x0.82), **When** it is checked on A1, A1
   x0.82 variants, A3 (clamped: 1.0 and 1.0) and A4 (6/8: 0.5 and 0.5), **Then** it holds on all of them; the old
   declaration (invariant, tolerance 0.05) fails on A1, recorded as the counterexample.
3. **Given** the metric card for accent_alignment, **When** it is generated, **Then** it states the new relation and
   the known failure modes (gap > 17.8 changes the value under velocity scaling; clamp hides changes for |d| >= 32;
   drums are included; in 6/8 an eighth grid has no off-beat and gives 0.5).

---

### User Story 2 - A target on a metric with no weight is refused (Priority: P1)

The progressive_trance weight profile declares a syncopation target 0.3 but gives syncopation no weight, so the
target is never used (R12 §3.4 failure mode 4).

**Acceptance Scenarios**:

1. **Given** the weight profiles, **When** the declaration check runs, **Then** every profile target names a metric
   with a non-zero weight in the same profile; a planted profile with a zero-weight target is refused naming the
   profile and metric.
2. **Given** the fixed progressive_trance profile, **Then** composite values are unchanged on the existing composite
   fixtures (the dead target never contributed).

---

### User Story 3 - Relation declarations are checked against the formula, not only for completeness (Priority: P2)

**Acceptance Scenarios**:

1. **Given** each declaration of kind invariant with a tolerance and a planted fixture listed for it, **When** the
   check runs, **Then** the metric's change on that fixture is within the tolerance, or the check fails naming the
   metric, relation and value (the A1 fixture is the first listed fixture).
2. **Given** the declaration table changes, **Then** its sha256 changes and the generated relation document is
   regenerated; the E41 deviation note names the old and new hash.

### Edge Cases

- Clamped values (|d| >= 32): both sides 1.0 (or 0.0); the new declaration holds with change 0.
- One side empty (no off-beat notes, 6/8 eighths): value 0.5 with confidence 0.2 both before and after.
- Velocity rounding: both round-half-up and truncation of the scaled velocity are covered by the declaration.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The (rhythm.accent_alignment, MG-287 velocity x0.82) declaration MUST change from "invariant, tolerance
  0.05" to known-change with direction "does not move away from 0.5" (|value - 0.5| does not increase) through a new
  reason key `mg287_vel_acc_toward_half`, with a reason derived from the formula (0.5 + d/64, d scales by 0.82 before rounding and clamping).
- **FR-002**: The relation declaration check MUST include the A1, A1 x0.82 (both roundings), A3 and A4 fixtures with
  hand values and assert the new declaration on each; it records the old declaration's failure on A1 as the
  counterexample.
- **FR-003**: The metric card text for rhythm.accent_alignment MUST state the corrected relation and the failure
  modes listed in story 1, scenario 3; the generated card and relation documents are regenerated from the registry.
- **FR-004**: The declaration check MUST refuse a weight profile whose target names a metric without a non-zero
  weight in that profile, over every genre and every preset profile and over a planted profile built by the check;
  the progressive_trance syncopation target is removed (it never contributed), leaving every
  composite value unchanged.
- **FR-005**: The change lands only after the lead messages this slot that the E41 run is done and its quiet window
  closed; the E41 deviation note (written by the lead, not by this feature) records the old and new table sha256; RC1 reports keep the old cell as run.
- **FR-006**: No other declaration, metric formula or weight changes.

### Key Entities

- **Relation declaration**: (metric, relation) → kind, map or direction, tolerance, reason.
- **Weight profile**: name, weights, targets.
- **Planted relation fixture**: notes, hand value before and after the relation.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: accent_alignment equals the hand values on A1, A1 x0.82 (2 variants), A3 and A4 to 1e-9 (5 of 5).
- **SC-002**: The new declaration holds on 5 of 5 fixtures; the old one fails on A1.
- **SC-003**: 0 weight-profile targets without weight after the fix; the planted zero-weight profile is refused.
- **SC-005 (evidence)**: SC-001..SC-003 by `core.r6_metric_relation_declarations`
  (tests/r6/metamorphic/relation_declarations_check.cpp); SC-004 by the existing composite and metric-card tests
  (`-R "composite|r6_metric_(validity|cards)"`) in the targeted run log.
- **SC-004**: Composite values on the existing composite fixtures are identical before and after.

## Assumptions

- Hand values come verbatim from R12 §3.5 and P06; research owns them.
- The E41 deviation note is written by the lead in the E41 entry's deviation file; this feature supplies the hashes.
