# Tiers Requirements Quality Checklist: Test tiers T0-T3 (MG-1014)

**Purpose**: Validate the quality of the tier requirements (membership, refusals, presets, manifests, AC05, AC06,
constraints) before tasks and implementation
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is
implemented. `/speckit-implement` reads these markers and does not change them. Depth: standard; audience: reviewer
(lead merge); evaluated autonomously by the feature agent as instructed.

## Requirement Completeness

- [x] CHK001 Is the rule that every registered test carries exactly one primary tier stated with the closed set of primary labels? [Completeness, Spec §FR-001]
- [x] CHK002 Is the fail-safe default (unlisted test goes to the gate tier) stated as a requirement and not only as a planning note? [Completeness, Spec §FR-001]
- [x] CHK003 Is the delivered fast-tier membership defined by a concrete naming rule? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK004 Are all refusal causes listed (missing disposition, unregistered entry, duplicate, two tiers, paid label, paid command, incomplete unavailable declaration)? [Completeness, Spec §FR-003, §FR-004, §FR-005, §FR-008]
- [x] CHK005 Are the presets per tier and per build family named? [Completeness, Spec §FR-007]
- [x] CHK006 Is the content of a membership manifest defined (tier, configuration, sorted names, count)? [Completeness, Spec §FR-009, Key Entities]
- [x] CHK007 Are the required fields of an unavailable-check declaration (reason, follow-up id) specified? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK008 Is "paid-run test" defined by an observable criterion (label or command argument) rather than intent? [Clarity, Spec §FR-005]
- [x] CHK009 Is "disposition reference" defined, including who validates that the referenced audit row exists? [Clarity, Assumptions]
- [x] CHK010 Is "not run" defined in terms of what the run report shows and what the passed count excludes? [Clarity, Spec §FR-008, US3]
- [x] CHK011 Is "one rerun" tied to the gate's existing rule rather than a new retry policy? [Clarity, Spec §FR-010, Assumptions]
- [x] CHK012 Is the configuration in which gate == full run must hold named explicitly? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK013 Is fast-tier membership consistent between FR-002, the Clarifications and the Assumptions? [Consistency]
- [x] CHK014 Is the paid refusal consistent between FR-005, US1 scenario 5 and the plan's research R3 (configure versus reconciliation)? [Consistency]
- [x] CHK015 Do FR-006 (no membership change) and FR-003 (extended/release only with disposition) agree that the delivered map has no extended or release entries? [Consistency, Spec §FR-006, SC-002]
- [x] CHK016 Is the edge-case statement on late registrations consistent with the requirement that every test gets a tier? [Consistency, Edge Cases, Spec §FR-001]

## Acceptance Criteria Quality

- [x] CHK017 Are SC-001..SC-006 stated as counts or zero-differences that can be checked without judgement? [Measurability]
- [x] CHK018 Does AC05 have an acceptance scenario for each of fast pass, gate failure with rerun, and rerun-only pass? [Acceptance Criteria, US2]
- [x] CHK019 Does AC06 have both a positive scenario and a refusal scenario? [Acceptance Criteria, US3]

## Scenario and Edge Case Coverage

- [x] CHK020 Are empty tiers (extended and release at delivery) addressed so an empty run is not an error? [Edge Case]
- [x] CHK021 Are configuration-specific tests (Windows-only, Qt-only) addressed for stale-entry detection? [Edge Case, Spec §FR-004]
- [x] CHK022 Is coexistence with existing labels (governance, evidence, windows_only, bench) specified? [Edge Case]

## Non-Functional, Constraints and Dependencies

- [x] CHK023 Is the "no membership change before X06 and the every-test audit" constraint stated as a requirement? [Constraint, Spec §FR-006]
- [x] CHK024 Is the "no workflow change" decision stated with when tier CI jobs arrive? [Constraint, Spec §FR-011]
- [x] CHK025 Are custody paths and the no-compile/link-change rule stated? [Constraint, Spec §FR-012, SC-006]
- [x] CHK026 Is the predecessor MG-1007 and its effect on implementation timing documented? [Dependency, Assumptions]
- [x] CHK027 Is it stated that no timing samples are part of this feature? [Constraint, Plan Technical Context]

## Notes

- Evaluation 2026-12-09: CHK003, CHK012 and CHK016 failed on first read; fixed in spec.md (FR-002 fast rule, FR-006
  names the agent Ninja Release configuration, the late-registration edge case now matches the deferred tier pass).
  CHK014 was fixed in the plan step (FR-005 split). All 27 items pass after the fixes.
