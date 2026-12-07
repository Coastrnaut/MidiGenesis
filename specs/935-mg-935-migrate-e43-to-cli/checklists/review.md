# Requirements Review Checklist: E43 migration (MG-935)

**Purpose**: Review the quality of the E43 migration requirements against research's equivalence checklist (conditions
1-9, row O10, section 5.5, the E43 row, T3) and B1/B2 before tasks and implementation
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 - Are the run files whose byte identity is required (result.json, songs.json, metrics.json, levels-manifest-h.json, raw.json) all named? [Completeness, Spec §SC-002, §FR-007]
- [x] CHK002 - Is every old studio call (argv, order, count, stop after a song's first failed seed) specified for row O10? [Completeness, Spec §FR-003]
- [x] CHK003 - Are the five recorded-input refusal reasons and their technical-failure record specified? [Completeness, Spec §FR-008]
- [x] CHK004 - Is the full set of registered constants listed for describe and the constants census? [Completeness, Spec §US3, §FR-009]
- [x] CHK005 - Are the proposed path-map rows and the equivalence report contents (inputs, classes, per-field verdicts) required? [Completeness, Spec §FR-012]
- [x] CHK006 - Is the condition 9 key-presence requirement tied to a named list of keys read? [Completeness, Spec §FR-011, contracts/entry-e43.md]

## Requirement Clarity

- [x] CHK007 - Is "within tolerance" bound to the reproduction-rules.md Track B tolerances and limited to floating-point order differences? [Clarity, Spec §SC-002]
- [x] CHK008 - Is the oracle revision defined precisely enough to reproduce (which commit, how exported)? [Clarity, Spec §Assumptions, research R8]
- [x] CHK009 - Is "the version 1 manifest" defined by its repository paths? [Clarity, Spec §US3-3, §FR-005]
- [x] CHK010 - Are the overridable constants named and is every other name's refusal code stated? [Clarity, Spec §FR-009]
- [x] CHK011 - Is the in-process use of the studio summary code explained with its proof obligation (equal to the studio commands)? [Clarity, Spec §Clarifications, research R1]

## Requirement Consistency

- [x] CHK012 - Do the user story steps, FR-003 and the clarifications agree that no new studio call is declared? [Consistency, Spec §US1, §FR-003]
- [x] CHK013 - Are the outcome rules in FR-006 consistent with the data-model outcome transitions? [Consistency, data-model.md]
- [x] CHK014 - Is the D-class definition consistent between the clarifications, FR-013 and research R11? [Consistency]

## Acceptance Criteria Quality

- [x] CHK015 - Are SC-001..SC-005 each objectively measurable (line count, field counts, 3 of 3 cases, census, named tests)? [Measurability, Spec §SC]
- [x] CHK016 - Do the named CTest tests match the plan's acceptance regex (`research.r7_equiv_e43`, `research.r6_e43`)? [Acceptance Criteria, Spec §SC-005]

## Scenario Coverage

- [x] CHK017 - Are the three failure-path cases (technical failure, not_estimable, not_run) each given a concrete planted case? [Coverage, Spec §US2-3]
- [x] CHK018 - Are the E43 pinned behaviours (level_set_mismatch on M, v1 level-set paths, H never run before unseal) each given a scenario? [Coverage, Spec §US1-3, §US3-2, §US3-3]
- [x] CHK019 - Is the requirement that each of the 27 T3 assertions is covered by a new-code test stated, with the old test changed only in its load path (B2)? [Coverage, Spec §FR-010]
- [x] CHK020 - Are dry and mock modes covered (no raw table, no raw_tables, never of record)? [Coverage, Spec §FR-007, Edge Cases]

## Edge Case Coverage

- [x] CHK021 - Are the crash, refused, dropped construct, inapplicable song, fewer-than-2 values, control-holds, below-minimum-clusters and MDE-bound cases defined? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK022 - Are custody rules (never out/r6-holdout, its backup or sealed briefs; no registered run in the slot) stated as requirements? [Security, Spec §FR-013]
- [x] CHK023 - Is the rule that S-input estimates are never written into a report or message stated? [Privacy/No-peek, Spec §FR-012]
- [x] CHK024 - Is the section 5.5 rule (the analysis refuses recorded files without a manifest of the same run) stated? [No-peek, Spec §FR-008]
- [x] CHK025 - Is the no-holdout-content and no-absolute-path rule for run files carried over? [Privacy, Spec §FR-014]

## Dependencies & Assumptions

- [x] CHK026 - Are the predecessors (MG-907, MG-909, MG-929, MG-899, MG-901, MG-902) and the wait before implementation documented? [Dependency, Spec §Assumptions]
- [x] CHK027 - Is the frozen text (entry text, claim-table rules, multiplicity registry, decision rules, pre-run rows) required byte-unchanged with `freeze --check`? [Assumption, Spec §SC-005]
- [x] CHK028 - Is the backward compatibility of the MG-929 studio commands after the options change required? [Dependency, Spec §FR-004]

## Notes

- Evaluate each item against spec.md, plan.md, research.md, data-model.md and contracts/ before /speckit-analyze.

## Review (2026-12-07)

28/28 met after three spec fixes: FR-010 names the export command of the oracle (CHK008), FR-014 adds the no holdout
content / no absolute path rule and the oracle commit in the report (CHK025), US2-3 names a concrete not_run planting
(CHK017).

Recheck 2026-12-07 after the strict-reader FR (research condition 10): all items still met; the FR defines required vs optional from the emitter source with citations in the contracts, and adds one planted missing-required-key case per entry.
