# Mutation Catalog Requirements Quality Checklist: MG-277 Mutation catalog

**Purpose**: Reviewer-owned "unit tests for the requirements" of the mutation catalog (invariants, seeds, locks, constraints, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the implementation is complete. Generated unchecked; depth Standard; audience: lead reviewer (PR).

## Requirement Completeness

- [x] CHK001 - Does every catalog operator have a stated change and a stated precondition in the postcondition tables? [Completeness, Spec §Operator postconditions]
- [x] CHK002 - Is the "preserves everything else" rule stated once and applicable to every operator, including program and controller operators? [Completeness, Spec §FR-004]
- [x] CHK003 - Are the five families and the minimum per-family count specified? [Completeness, Spec §FR-001, §SC-001]
- [x] CHK004 - Is the count before the feature (6) and how it is counted (round-1 set excluded from the catalog) documented? [Completeness, Spec §Context]
- [x] CHK005 - Are identity rules for kept, added and removed notes specified? [Completeness, Spec §FR-004, §FR-005]

## Requirement Clarity

- [x] CHK006 - Is "editable note" defined precisely enough to decide every note in a composition (track lock, note lock, section lock, region by onset)? [Clarity, Spec §FR-004, §Clarifications]
- [x] CHK007 - Is the allowed pitch range unambiguous for tracks whose existing notes lie outside the role range? [Clarity, Spec §Clarifications]
- [x] CHK008 - Are rounding rules (half rounds down, integer division, clamping) stated for every arithmetic postcondition? [Clarity, Spec §Operator postconditions]
- [x] CHK009 - Is "beat" defined consistently (quarter-note grid) across rhythm and expression operators, and is the limitation for compound meters acknowledged? [Clarity, Assumption, Spec §Assumptions]
- [x] CHK010 - Is the selection rule for single-item operators (uniform by seed among qualifying items) stated? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK011 - Is the error precedence (unknown_op, bad_target, no_material, locked, operator precondition) consistent with the edge-case list? [Consistency, Spec §Clarifications, §Edge Cases]
- [x] CHK012 - Do lock requirements agree with Constitution Principle IV (locks fail closed across all engines)? [Consistency, Spec §User Story 2]
- [x] CHK013 - Is the preservation of round-1 behaviour (FR-008) consistent with the catalog being a separate API, so no historical fixture changes? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [x] CHK014 - Is each acceptance criterion (seed, postcondition, full lock, partial lock) objectively verifiable per operator? [Measurability, Spec §FR-009, §SC-002]
- [x] CHK015 - Is the performance criterion quantified (bounded complexity, size cap, harness time)? [Measurability, Spec §FR-007, §SC-005]
- [x] CHK016 - Is "composition unchanged on error" testable byte-for-byte? [Measurability, Spec §FR-006]

## Scenario and Edge Case Coverage

- [x] CHK017 - Are empty composition, empty track, unpitched track and missing chords covered for every family? [Coverage, Spec §Edge Cases]
- [x] CHK018 - Are notes overlapping the region end and additions into locked sections covered? [Edge Case, Spec §Edge Cases, §FR-005]
- [x] CHK019 - Is automatic track choice covered when some candidate tracks are locked? [Coverage, Spec §Clarifications]
- [x] CHK020 - Are meter changes and non-4/4 bars addressed by region and bar-based operators? [Edge Case, Gap]

## Non-Functional, Dependencies and Constraints

- [x] CHK021 - Is the offline, network-free, Qt-free requirement stated for the catalog? [Non-Functional, Spec §FR-010]
- [x] CHK022 - Are dependencies limited to existing core modules with no new third-party code or license impact? [Dependency, Plan §Technical Context]
- [x] CHK023 - Are research sources recorded with claims, limitations and provenance? [Traceability, research.md]
- [x] CHK024 - Is the required evidence (red-phase log, native Debug/Release and core gates) specified? [Traceability, Plan §Constitution Check]
- [x] CHK025 - Are non-goals (no quality claim, no change to evolve loop) explicit? [Scope, Spec §Non-Goals]

## Notes

- Reviewer-owned; `/speckit-implement` reads but never toggles these markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked exact per-operator change/preserve postconditions with lock audits on a copy, crossover origins recorded per note and chord, the exact toy oracle for diversity search, and region-restricted refinement through catalog operators only. The MG-279/280 primary sources are recorded honestly as pending register verification (follow-up for the lead).
