# Review Checklist: MG-929 lab check-set and validity levels --summary rho

**Purpose**: Requirements-quality review before analyze (completeness, clarity, consistency, equivalence evidence, scope, privacy, exit codes)
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text satisfies the item; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are all fields of the check result (kind, outcome, matches, expected/actual/regenerated sha256, compared, differing, entries) listed? [Completeness, Spec §FR-001, Data model]
- [x] CHK002 Is the level-manifest regeneration rule (order levels then seeds, comparison key song id and construct) stated? [Completeness, Spec §FR-002]
- [x] CHK003 Are both level-result sources (recorded list, in-process folder) defined with seeds and song ids? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK004 Is the E06/E60 regeneration tied to the scripts' make_cases() seeds and random calls? [Completeness, Spec §FR-004]
- [x] CHK005 Are every summary output (song rows, metric rows, controls, verdict counts, void) and constants (threshold, resamples, seed, minimum clusters) listed? [Completeness, Spec §FR-005]
- [x] CHK006 Are the statistics methods to reproduce enumerated, including Python's compensated sum? [Completeness, Spec §FR-006]
- [x] CHK007 Is the recorded list shape (stratum, results with song, seed, file, status) defined? [Completeness, Spec §Key Entities, Data model]

## Requirement Clarity

- [x] CHK008 Is "matches" for case sets defined (value comparison) and separated from the reported hashes? [Clarity, Spec §Clarifications]
- [x] CHK009 Is the behaviour for a manifest that is not frozen (no comparison, outcome) unambiguous? [Clarity, Spec §US1 scenario 4, Clarifications]
- [x] CHK010 Is the tolerance for float equality stated (identical, or 1e-12 only where summation order differs)? [Clarity, Spec §SC-003]
- [x] CHK011 Is the handling of an excluded or refused seed (the song leaves every metric row) stated? [Clarity, Spec §US2 scenario 4, Data model]

## Requirement Consistency

- [x] CHK012 Do the Clarifications (two sources, value comparison, manifest_not_frozen, verdicts exit 0, stratum and min clusters) agree with FRs and the contract? [Consistency, Spec §Clarifications, contracts]
- [x] CHK013 Are outcome names consistent across spec, data model and contract (matches, differs, level_set_mismatch, manifest_not_frozen; summarised, void)? [Consistency]
- [x] CHK014 Is the unchanged behaviour of `validity levels` without `--summary` stated in spec and contract alike? [Consistency, Spec §Edge Cases, contracts]

## Acceptance Criteria Quality

- [x] CHK015 Are success criteria countable (2 of 2 case sets, 1 planted change each, exact mismatch count)? [Measurability, Spec §SC-001, SC-002]
- [x] CHK016 Is the named CTest regex given exactly as the plan's acceptance? [Measurability, Spec §SC-004]

## Equivalence Evidence

- [x] CHK017 Is the equivalence log named with input classes D, S, P and per-case old/new results? [Traceability, Spec §FR-010]
- [x] CHK018 Are the Python reference functions named for each output (E43 functions, make_cases, stats methods)? [Traceability, Spec §Input, FR-005, FR-006]
- [x] CHK019 Is the pinned mismatch test (planted or version 2 regeneration with its count) required? [Traceability, Spec §US1 scenario 3]

## Scope and Safety

- [x] CHK020 Is it stated that registered inputs, out/r6-holdout and its backup are never used? [Coverage, Spec §FR-009]
- [x] CHK021 Are results required to hold no clock, host or absolute path? [Privacy, Spec §FR-008]
- [x] CHK022 Are the primary test, the stratum logic and the E39 raw table kept out of scope? [Scope, Spec §Assumptions]
- [x] CHK023 Is it stated that the frozen files and the Python stay unchanged by this feature? [Scope, Spec §Assumptions]

## Exit Codes and Edge Cases

- [x] CHK024 Does each command have its exit-code table (0, 2, 3, 4, 5) with diagnostic families? [Completeness, contracts, Spec §Edge Cases]
- [x] CHK025 Are fewer songs than the cluster minimum, constant metrics and non-finite values covered? [Edge Case, Spec §Edge Cases]
- [x] CHK026 Are conflicting or missing source options covered? [Edge Case, Spec §Edge Cases]

## Notes

- `/speckit-implement` reads these markers and does not change them.
