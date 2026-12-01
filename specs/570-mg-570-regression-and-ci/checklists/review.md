# Review Checklist: MG-570 Regression and CI

**Purpose**: Reviewer audit of the requirements quality for verifying gate and CI evidence (hashes, exact commit,
missing tests, read-only CI, offline CTest, honest verdict).
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer (lead) judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. Generated unchecked.

## Requirement Completeness

- [x] CHK001 - Are all required gate steps (configure, Release build and tests, Qt-free core configure, build and tests) listed with the presets they must use? [Completeness, Spec §FR-004]
- [x] CHK002 - Are all refusal conditions for a test log enumerated (summary, count, not run, skipped, disabled, failed, timeout)? [Completeness, Spec §FR-005]
- [x] CHK003 - Are the report fields that make the verdict auditable (hashes, commit, list hash, CI run) required? [Completeness, Spec §FR-009]

## Requirement Clarity

- [x] CHK004 - Is "exact source commit" defined (full 40-hex, present in history, clean tree)? [Clarity, Spec §FR-002]
- [x] CHK005 - Is "missing test" defined in both directions (registered but absent, present but unregistered)? [Clarity, Spec §FR-006]
- [x] CHK006 - Is the choice of CI run among several for one commit specified? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK007 - Are the core preset rules consistent between the lead's gate (core Debug) and worktree runs (core Release)? [Consistency, Clarifications]
- [x] CHK008 - Is the offline CTest scope consistent with the no-network rule while still covering the latest recorded gate? [Consistency, Spec §FR-010]

## Acceptance Criteria Quality

- [x] CHK009 - Can "no pass on missing tests" be measured without trusting the gate's own summary? [Measurability, Spec §FR-006, §SC-003]
- [x] CHK010 - Is every refusal class covered by a planted defect in the self-test requirement? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are cancelled, superseded and missing CI runs addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK012 - Is a CI failure before the test step (for example installing Qt) addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is the absence of a registered list treated as refusal rather than pass? [Coverage, Spec §US2/AC4]
- [x] CHK014 - Are non-run-gates ledger checks excluded when selecting the latest gate? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK015 - Is read-only use of the repository, ledger and CI service required? [Non-Functional, Spec §FR-007, §FR-008]
- [x] CHK016 - Is the time cost of producing a registered list stated and kept out of CTest? [Non-Functional, Spec §Assumptions]
- [x] CHK017 - Is privacy addressed (no tokens, names or personal paths in reports)? [Gap]

## Dependencies and Assumptions

- [x] CHK018 - Is the dependency on the lead running run-gates.ps1 (not this feature) stated? [Dependency]
- [x] CHK019 - Is the hosted CI's scope (Release tests only, no core preset, Qt 6.11.1) stated? [Assumption, Spec §Assumptions]
- [x] CHK020 - Is the requirement to record the live verdict whatever it is stated? [Spec §FR-011]

## Notes

- `/speckit-implement` reads checklist state but does not change markers. Left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; automated evidence only; owner-pending human checks labelled; divergences recorded in each feature's evidence
