# Integrity Requirements Quality Checklist: MG-137 Baseline evidence reconciliation

**Purpose**: Unit-test the requirements for historical-record immutability, evidence verification, report completeness and negative paths
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the implementation is done. `/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [x] CHK001 Are all record fields that must stay unchanged (state, checks, evidence, notes, real-validation sub-gate, divergence) covered by the immutability requirement? [Completeness, Spec §FR-001]
- [x] CHK002 Are all evidence kinds a historical record can cite (step logs, run manifests, real-validation evidence) enumerated for verification? [Completeness, Spec §FR-002]
- [x] CHK003 Does the spec state what the report must contain for each blocked feature (blocker text and owner action)? [Completeness, Spec §FR-005]
- [x] CHK004 Are requirements defined for how the frozen digest is created and protected from silent regeneration? [Gap, Spec §Key Entities]

## Requirement Clarity

- [x] CHK005 Is "unchanged" defined precisely enough to decide key-order and whitespace differences? [Clarity, Spec §Clarifications]
- [x] CHK006 Is "superseded in scope" defined with an exact ID list and its source? [Clarity, Spec §US2-3, Assumptions]
- [x] CHK007 Is the meaning of "stale report" specified so a check can decide it objectively? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK008 Are FR-006 (no new checks on historical records) and the regression story (evidence recorded under MG-137) consistent with the ledger's predecessor rule? [Consistency, Spec §FR-006, US3]
- [x] CHK009 Is the active-ID count (165) consistent between the success criteria and the plan's ID range MG-137..MG-301? [Consistency, Spec §SC-004]

## Acceptance Criteria Quality

- [x] CHK010 Can SC-003 ("a single deliberate change is detected") be measured with a defined set of mutation cases? [Measurability, Spec §SC-003]
- [x] CHK011 Are pass/fail outcomes defined as observable results (exit status and named item) rather than prose? [Measurability, Spec §FR-003]

## Scenario and Edge Case Coverage

- [x] CHK012 Are requirements defined for an unreadable snapshot (shallow history) that still prevent a silent pass? [Edge Case, Spec §Edge Cases]
- [x] CHK013 Are requirements defined for an evidence file that is present but empty or truncated? [Edge Case, Gap]
- [x] CHK014 Is the behaviour specified when a historical record is missing entirely or a new record is inserted among MG-001..MG-136? [Edge Case, Gap]

## Non-Functional and Dependencies

- [x] CHK015 Is a time bound specified for the complete check so it fits in the test suite? [Non-Functional, Gap]
- [x] CHK016 Is the dependency on the baseline snapshot commit and the archived round-1 plan documented as an assumption? [Assumption, Spec §Assumptions]

## Notes

- Reviewer pass 2026-11-30 (autonomous, owner instruction "use best judgement"): CHK004, CHK013, CHK014 and CHK015 were gaps; spec amended (FR-008, FR-009, edge cases, SC-003 mutation set). All 16 items now satisfied.
