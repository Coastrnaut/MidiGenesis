# Requirements Review Checklist: E29 migration (MG-933)

**Purpose**: Unit tests for the requirements of the E29 equivalence migration (frozen computation, the three pins,
recorded inputs with the declared trace call, D/S/P inputs and the SONG_IDS override, failure paths, B1, B2,
condition 9)
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is
done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [ ] CHK001 - Does the spec list every run file and result field the old `finish` wrote, so "the same computation" is checkable field by field? [Completeness, Spec §FR-003]
- [ ] CHK002 - Are all studio calls of today (import, auto run, auto log, export, auto curve; O singles, L24, rerun, recorded stratum) enumerated for the O10 comparison? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the added `auto log --trace` call named with its budget values and stated as declared rather than silent? [Completeness, Spec §Clarifications, Plan G1]
- [ ] CHK004 - Are all registered constants named for `describe`, including RULES and the DEVIATIONS notes? [Completeness, Spec §FR-005]
- [ ] CHK005 - Are the overridable constants (SONG_IDS) and the registered-mode refusal stated? [Completeness, Spec §FR-005, Contract]
- [ ] CHK006 - Is the condition-9 key list given for log, trace, curve and run envelopes? [Completeness, Spec §FR-010, Contract]

## Requirement Clarity

- [ ] CHK007 - Is "census before the arms" defined as the k < 5 rule deciding not_estimable regardless of the arm contrast? [Clarity, Spec §US3-1]
- [ ] CHK008 - Is the "ties reported" pin reconciled with byte-identical result.json without adding a field? [Clarity, Spec §US3-2, Clarifications]
- [ ] CHK009 - Is the anytime AUC defined (mean over evaluations 1-12, early stop keeps the last value)? [Clarity, Spec §US3-3]
- [ ] CHK010 - Is where k is computed stated, given O runs live in separate workspaces? [Clarity, Spec §Clarifications, Plan G2]
- [ ] CHK011 - Is the oracle revision defined unambiguously? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK012 - Is the trace call consistent with O10's byte identity of today's recorded files? [Consistency, Spec §FR-002, Plan G1]
- [ ] CHK013 - Are the not_estimable reasons in the contract consistent with the spec's edge cases and FR-003? [Consistency, Contract, Spec §Edge Cases]
- [ ] CHK014 - Do the allowed input classes (D, S, P; no I) match the E29 row of the checklist? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [ ] CHK015 - Are the success criteria countable (lines, fields identical, cases, pins, constants)? [Measurability, Spec §SC-001..005]
- [ ] CHK016 - Is the only field allowed to differ (`overrides`) named and required to be listed? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK017 - Are the three failure paths (technical failure, not_estimable, not_run) defined with E29-specific cases? [Coverage, Spec §US2-3, Clarifications]
- [ ] CHK018 - Are the five MG-909 refusals and the extra/reordered call cases required? [Coverage, Spec §FR-004, SC-003]
- [ ] CHK019 - Are early stops (no binaries, no `auto run`), an O single failure, all-tie differences and absent corpus sources covered? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies and Safety

- [ ] CHK020 - Are the forbidden inputs (registered mode, R6-004 briefs as run inputs, holdout, backup, sealed briefs) and the no-estimate-in-reports rule stated? [Safety, Spec §FR-008]
- [ ] CHK021 - Is the B2 rule (old test load path only, assertions unchanged) stated? [Completeness, Spec §FR-007]
- [ ] CHK022 - Are predecessors and the implement-after-main rule documented? [Dependency, Spec §Assumptions]
- [ ] CHK023 - Is the frozen-text rule stated with `freeze --check`? [Completeness, Spec §FR-011]
- [ ] CHK024 - Is the time bound of a dry run stated? [Non-Functional, Plan §Technical Context]

## Notes

- Generated 2026-12-07; items unticked until evaluated.
