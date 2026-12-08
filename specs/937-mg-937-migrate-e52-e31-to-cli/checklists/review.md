# Requirements Review Checklist: E52 and E31 migration (MG-937)

**Purpose**: Review the E52/E31 migration requirements against research's equivalence checklist (conditions 1-9, row
O10, section 5.5, the E52 and E31 rows, T3), I2, B1/B2, the class I test split, the no-provider rule and failure paths
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied, not that code is done.
`/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 - Are the run files of each entry whose byte identity is required named (per-passage.jsonl, result.json; albums.json, conformance.json, orders.json, raw.json, result.json)? [Completeness, Spec §US1-2, §US2-2, §FR-005, §FR-008]
- [x] CHK002 - Are E31's studio calls (argv, order, count, early stops) specified for row O10? [Completeness, Spec §FR-007]
- [x] CHK003 - Are E52's declared calls (theory fixtures generate, theory key --batch) and their call map required? [Completeness, Spec §FR-002, §FR-003, §FR-013, Clarifications]
- [x] CHK004 - Are the recorded-input refusals and their technical-failure record specified for both entries? [Completeness, Spec §FR-009]
- [x] CHK005 - Are the overridable constants of each entry listed and every other name refused? [Completeness, Spec §FR-010]
- [x] CHK006 - Are both equivalence reports' contents required (oracle commit, inputs and classes, per-field verdicts, census, failure paths, call map, path-map rows)? [Completeness, Spec §FR-013]
- [x] CHK007 - Are the keys read from studio output named for the key-presence test? [Completeness, Spec §FR-012, data-model.md]
- [x] CHK008 - Is every E52 statistic of the row named (exact binomial, Wilson, exact McNemar, cluster bootstrap, Cohen kappa)? [Completeness, Spec §FR-005]
- [x] CHK009 - Is every E31 statistic of the row named (Wilcoxon exact or sign test, Hodges-Lehmann with percentile bootstrap, MDE)? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK010 - Is the batch key call's row-level failure rule (row exit, whole-call crash or timeout) stated? [Clarity, Spec §Clarifications, §Edge Cases]
- [x] CHK011 - Is the `as` estimator's handling unambiguous (one refused call, coverage and secondary refused, never scored; deviation-log row 33)? [Clarity, Spec §US3-5, §FR-003]
- [x] CHK012 - Is "class I" for the test split defined in terms of what may and may not be computed on it? [Clarity, Spec §FR-014, §Clarifications]
- [x] CHK013 - Is the source of reference estimates (theory_reference in the step list, handed through the steps file) explicit? [Clarity, Spec §FR-004, §Clarifications]
- [x] CHK014 - Is the E31 album-file layout (names, JSON layout, sha256 listing) specified? [Clarity, Spec §FR-006, §Clarifications]
- [x] CHK015 - Are "D", "S", "P" and "I" input classes defined with the concrete inputs per entry? [Clarity, Spec §US3-1, §US3-2, research.md R10]

## Requirement Consistency

- [x] CHK016 - Is the batch call (FR-003) consistent with row O10 by an explicit declared-call reading? [Consistency, Spec §FR-003, §Clarifications]
- [x] CHK017 - Does the SPLIT override (FR-010) agree with the rule that the test split is never scored (FR-014)? [Consistency, Spec §FR-010, §FR-014]
- [x] CHK018 - Does the raw-table requirement match the old write rule (written whenever a link value was measured)? [Consistency, Spec §FR-008]
- [x] CHK019 - Do the user stories' line limits (50-120) agree with FR-001 and SC-001? [Consistency, Spec §US1-1, §FR-001, §SC-001]
- [x] CHK020 - Is the B-C "identical by construction" pin consistent between the row and the stories? [Consistency, Spec §US3-6, §FR-008]

## Acceptance Criteria Quality

- [x] CHK021 - Is "identical" measurable (per field, byte identity or Track B tolerance, zero different fields)? [Measurability, Spec §SC-002]
- [x] CHK022 - Are the failure-path cases counted (one technical failure, one not_estimable, one not_run per entry; 6 of 6)? [Measurability, Spec §US3-3, §SC-003]
- [x] CHK023 - Is the I2 acceptance measurable (theory_reference sha256 unchanged, import location tested)? [Measurability, Spec §FR-004, §SC-004]
- [x] CHK024 - Are the four named CTest tests and freeze --check stated as pass criteria? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK025 - Are E52's not_estimable branches (no theory key, group mismatch, no scored primary) and the unattainable-test MDE note covered? [Coverage, Spec §Edge Cases]
- [x] CHK026 - Are E31's not_estimable branches (no binaries, no auto album, blocker, incomplete) and crash/refusal per call covered? [Coverage, Spec §Edge Cases, §US2-3]
- [x] CHK027 - Are T3 pinned behaviours of both old tests required to keep passing with only load-path edits, plus new tests per pinned behaviour? [Coverage, Spec §FR-011]

## Non-Functional, Dependencies and Assumptions

- [x] CHK028 - Is the no-provider rule explicit for E31 (offline provider only) and the offline default for both? [Security, plan.md Constraints, contracts/entry-e31.md]
- [x] CHK029 - Are custody limits stated (never out/r6-holdout or its backup, never R6-004 main-set songs or test-split outcomes in comparisons)? [Security, Spec §FR-014]
- [x] CHK030 - Are the predecessors (MG-907, MG-909, MG-924, MG-928, G7a stats) listed as assumptions? [Dependency, Spec §Assumptions]
- [x] CHK031 - Is the research-owned path map excluded from edits, with rows proposed in the reports? [Assumption, Spec §Assumptions, §FR-013]

## Notes

- Evaluate against spec.md, plan.md, research.md, data-model.md and contracts/ before /speckit-analyze.

## Review (2026-12-07)

31/31 met after two spec fixes: FR-008 now states the raw table is written whenever a link value was measured, as the
old script does, instead of "run of record only" (CHK018); FR-014 defines the test split's class I check as the fixture
generator call plus the passage step's frozen group-hash comparison with no `entry analyze` on it, and research R2 and
the E52 contract move the group check into the passages step (CHK012, CHK017).

Recheck 2026-12-07 after the strict-reader FR (research condition 10): all items still met; the FR defines required vs optional from the emitter source with citations in the contracts, and adds one planted missing-required-key case per entry.
