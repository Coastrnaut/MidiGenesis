# Build-readiness checklist: Theory definitions and label follow-up (version 2)

**Purpose**: Requirements-quality review (completeness, clarity, consistency, measurability, scope) before tasks and implement
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-writing criterion met; it does not mean the work is done.
Review 2026-12-05 (feature agent, autonomous run): items found unmet were fixed in spec.md or plan.md first (noted per item).

## Requirement Completeness

- [x] CHK001 Does every deferred item (C1-C13) have its own functional requirement naming source finding, rule text and fixtures? [Completeness, Spec §FR-003-FR-015]
- [x] CHK002 Is the precedence among several not-applicable reasons that apply to one rule defined? [Gap, Spec §FR-003] (fixed: order `no_upper_pair`, `no_chord_map`, `no_key`, `no_phrase_end`)
- [x] CHK003 Is the set of rules over which a worked example's `rules_not_applicable` is computed defined? [Gap, Spec §FR-004] (fixed: the located rules, defined in Terms)
- [x] CHK004 Is the absence of a C7 fixture justified or a fixture named? [Gap, Spec §FR-009] (fixed: C7 adds none; `pf.crossed_pop` is the pop passage)
- [x] CHK005 Are the fields of a change-log entry, including the implementation status values, specified? [Completeness, Spec §FR-002, data-model.md]
- [x] CHK006 Does the spec state which version 1 files are protected and how their immutability is measured? [Completeness, Spec §FR-001, §SC-003]

## Requirement Clarity

- [x] CHK007 Is the checker family of a worked example derivable objectively from the passage? [Clarity, Spec §Terms] (fixed: the section number in the id)
- [x] CHK008 Is "one beat" in the crossing persistence rule quantified in ticks? [Clarity, Spec §FR-008] (fixed: PPQ ticks, 480)
- [x] CHK009 Is "non-chord tone" in the ornamented resolution rule defined? [Clarity, Spec §FR-010] (fixed)
- [x] CHK010 Are the `pre/1` snap and bridging thresholds quantified relative to PPQ? [Measurability, Spec §FR-015] (fixed: PPQ/16, PPQ/4)
- [x] CHK011 Are "similar motion" and "interval class" for `vl.dim_to_perfect_fifth` defined (by version 1 section 2 terms)? [Clarity, Spec §FR-013]
- [x] CHK012 Is the `sep/1` line assignment stated deterministically (rank by pitch per onset)? [Clarity, Spec §FR-009]

## Requirement Consistency

- [x] CHK013 Is the number of new passages consistent between spec and plan? [Conflict, plan.md] (fixed: plan said 18, the spec names 17)
- [x] CHK014 Do FR-004 and the not-applicable edge case agree that a not-applicable family rule is also in `expected_absent`? [Consistency, Spec §FR-004, §Edge Cases]
- [x] CHK015 Do the self-test mutations in the plan cover every mutation of US1 scenario 5? [Consistency, Spec §US1, plan.md]
- [x] CHK016 Is the hard-negative label rule (drop double listing, keep version 1 `rules_not_applicable`) consistent with the clarification? [Consistency, Spec §Clarifications, §FR-004]

## Acceptance Criteria Quality

- [x] CHK017 Are SC-001-SC-005 countable (13 items, 139 labels, 0 bytes, 100%, byte-identical)? [Measurability, Spec §SC]
- [x] CHK018 Is each functional requirement traced to a named CTest? [Traceability, Spec §FR-017]

## Scenario and Edge Case Coverage

- [x] CHK019 Are the sealed test split and holdout explicitly out of reach of version 2? [Coverage, Spec §Edge Cases]
- [x] CHK020 Is the effect of version 2 rules on unrelabelled version 1 passages stated? [Coverage, Spec §Edge Cases]
- [x] CHK021 Are input-validity conditions for every new passage stated? [Coverage, Spec §US3 scenario 2]

## Non-Functional, Dependencies and Assumptions

- [x] CHK022 Are offline, 0 USD and no-user-path rules stated? [Non-Functional, Spec §FR-019]
- [x] CHK023 Is out-of-scope checker implementation stated with its follow-up path? [Assumption, Spec §Assumptions, §Clarifications]
- [x] CHK024 Is the deferred Albrecht-Shanahan example named with its waiting feature (MG-876)? [Dependency, Spec §FR-012]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
