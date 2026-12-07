# Requirements Review Checklist: E59 migration (MG-934)

**Purpose**: Unit tests for the requirements of the E59 equivalence migration (frozen computation, the three pins,
declared `lab control` calls with the kept analyze argv, S/I/P inputs and seeds, failure paths, B1, B2, condition 9)
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is
done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 - Does the spec list every run file and result field the old `analyze` wrote (controls.json, per-metric.json, result blocks)? [Completeness, Spec §FR-003]
- [x] CHK002 - Are all of today's studio calls enumerated with their argv for O10, and the added `lab control` calls stated as declared? [Completeness, Spec §FR-002]
- [x] CHK003 - Are all registered constants named for `describe`, including HEADLINE, RAW_TABLE_NOT_REPRESENTABLE and the deviations? [Completeness, Spec §FR-005]
- [x] CHK004 - Is the condition-9 key list given for snapshot, lab control, analyze (with and without the composite block) and metric cards? [Completeness, Spec §FR-010, Contract]
- [x] CHK005 - Is the cluster bootstrap count the runner checks (MG-721) carried by the new analysis? [Completeness, Plan H5]

## Requirement Clarity

- [x] CHK006 - Is "byte-identical controls" defined for every kind and every seed, including the chord/constant name map? [Clarity, Spec §US3-1, Clarifications]
- [x] CHK007 - Is "composite read from the studio result only" stated so that no composite is computed even when metrics would allow it? [Clarity, Spec §US3-2]
- [x] CHK008 - Is MG-895 parity defined as equality with the captured composite block's score? [Clarity, Spec §US3-3]
- [x] CHK009 - Is the controls listing format (keys kept, `bars` dropped, quarters float form) stated? [Clarity, Spec §Clarifications, Plan H3]
- [x] CHK010 - Is the oracle revision defined unambiguously? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK011 - Is keeping `analyze --all --input` without `--composite` consistent with the plan's "composite from studio analyze" wording, with the difference recorded? [Consistency, Spec §Clarifications, Plan H1]
- [x] CHK012 - Do the allowed input classes (S, I; P only for failure paths and refusals) match the E59 row? [Consistency, Spec §FR-008]
- [x] CHK013 - Are the seeds used in the equivalence run consistent with the comparator's seed refusal and with the controls pin over SEEDS? [Consistency, Plan H7]
- [x] CHK014 - Are the not_estimable reasons consistent between contract, edge cases and FR-003? [Consistency, Contract, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK015 - Are the success criteria countable (lines, fields, cases, pins with 3 kinds x 3 seeds, constants)? [Measurability, Spec §SC-001..005]
- [x] CHK016 - Is the only field allowed to differ (`overrides`) named? [Measurability, Spec §SC-002, Plan H7]

## Scenario and Edge Case Coverage

- [x] CHK017 - Are the three failure paths (technical failure, not_estimable, not_run) defined for E59? [Coverage, Spec §US2-3, Clarifications]
- [x] CHK018 - Are the five MG-909 refusals and the extra/reordered call cases required? [Coverage, Spec §FR-004, SC-003]
- [x] CHK019 - Are a failed reference realisation, a missing report list, unknown headline metrics, absent recorded sources and off-plan prompt-cluster counts covered? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies and Safety

- [x] CHK020 - Are the forbidden inputs (registered mode, holdout, backup, sealed briefs) and the no-estimate-in-reports rule stated, with R6-004 limited to class I? [Safety, Spec §FR-008, Assumptions]
- [x] CHK021 - Is the B2 rule (old test load path only, 35 assertions unchanged) stated? [Completeness, Spec §FR-007]
- [x] CHK022 - Are predecessors and the implement-after-main rule documented? [Dependency, Spec §Assumptions]
- [x] CHK023 - Is the frozen-text rule stated with `freeze --check`? [Completeness, Spec §FR-011]
- [x] CHK024 - Is the time bound of a dry run stated, given 10,000 resamples per bootstrapped row? [Non-Functional, Plan §Technical Context]

## Notes

- Generated 2026-12-07; evaluated the same day against spec.md, plan.md, research.md and contracts/: 24/24 met after
  three spec fixes (CHK005: FR-003 hands the cluster counts to the runner; CHK013: FR-008 states the SONGS/SEEDS
  overrides and the direct controls pin; CHK016: SC-002 names the `overrides` block).
