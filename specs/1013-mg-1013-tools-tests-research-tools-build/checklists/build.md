# Build Requirements Quality Checklist: Tools, tests and research-tools build option split (MG-1013)

**Purpose**: Unit tests for the requirements of the option split, core-only build, oracle warnings, incremental graph
and FP flag coverage
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the work is done.
Reviewed autonomously by the feature agent right after generation (CLAUDE.md lesson 2026-12-03).

## Requirement Completeness

- [x] CHK001 Are both new options named with their default values and the targets each one adds? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 Is the behaviour defined for every invalid option combination (tests on with tools off, tests on with research tools off, research tools on with tools off)? [Completeness, Spec §FR-002, §FR-004]
- [x] CHK003 Is "unchanged default outputs" stated with its one exception (oracle warning options) and the reason that exception does not reach the release folder? [Completeness, Spec §FR-003, Assumptions]
- [x] CHK004 Are the core-only conditions (Qt off, tests off, Python absent, docs absent) each given a requirement? [Completeness, Spec §FR-005, §FR-005a, §FR-005c]
- [x] CHK005 Is the research-tools-off configuration covered by a requirement, not only by a story? [Completeness, Spec §FR-005]
- [x] CHK006 Are evidence logs named for every check? [Completeness, Spec §FR-012]

## Requirement Clarity

- [x] CHK007 Is "two binary directories" specific about what must differ and what must hold in each (tool paths under their own directory)? [Clarity, Spec §FR-005]
- [x] CHK008 Is the pending documentation list given by exact path, with its owner and the condition under which it becomes empty? [Clarity, Spec §FR-005a, Edge Cases]
- [x] CHK009 Is "project warning level" defined by concrete compiler options for each compiler family? [Clarity, Spec §FR-006]
- [x] CHK010 Is "exactly its dependents" defined by explicit expected output sets rather than a heuristic? [Clarity, Spec §FR-008, contracts/build-options.md I1-I4]
- [x] CHK011 Is "research tool" defined by target names so the graph requirement can be judged? [Clarity, Spec §FR-009, US4 scenario 3]
- [x] CHK012 Is the method for "Python absent" stated so it does not alter the machine's Python installs? [Clarity, Spec §FR-005c, Clarifications]

## Requirement Consistency

- [x] CHK013 Do the refusal rules (FR-004) agree with the edge case "research tools off but a script asks for mg_evidence" (tests off, so no refusal)? [Consistency, Spec §FR-004, Edge Cases]
- [x] CHK014 Are the oracle warning requirements consistent with the existing oracle independence rule (no product link, include or define)? [Consistency, Spec §FR-006, §FR-007]
- [x] CHK015 Does the traceability table map every AC (AC01, AC02, AC03, AC06) to at least one FR and one named check? [Consistency, Spec Acceptance traceability]
- [x] CHK016 Is the full-build mode's exclusion from the default registration consistent between spec, plan and the tier owner (MG-1014)? [Consistency, Spec §FR-005b, plan Summary 4]

## Acceptance Criteria Quality

- [x] CHK017 Are the success criteria countable (0 differences, 2 of 2 directories, 100% of planted negatives, 0 non-pending docs reads)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK018 Does each planted negative have a stated expected refusal? [Measurability, Spec §SC-003, contracts]

## Scenario and Edge Case Coverage

- [x] CHK019 Are hosts without Ninja or a usable compiler addressed with a reported skip that is never a pass? [Edge Case, Assumptions, Constitution VI in plan]
- [x] CHK020 Is the case of a cache configured before this feature addressed? [Edge Case, Spec Edge Cases]
- [x] CHK021 Is the case of existing oracle sources that already warn addressed (fix, no new suppression)? [Edge Case, Clarifications]
- [x] CHK022 Is the stale-output case (deleted output) and the no-change case part of the incremental requirements? [Coverage, Spec §FR-008]

## Non-Functional, Custody and Dependencies

- [x] CHK023 Are custody exclusions (out/r6-evidence, out/r6-holdout, freeze worktree, bin-root) stated for every check? [Security, Spec §FR-011]
- [x] CHK024 Is it stated that no timing is taken and timing belongs to MG-1008? [Scope, Clarifications, traceability AC03]
- [x] CHK025 Are the dependencies (MG-1006 done, MG-1018 pending list, MG-1014 tiers, MG-1081 paid split) documented? [Dependency, Spec Sources, Assumptions]
- [x] CHK026 Is the unsafe-FP requirement specific about which blocks are planted and which flags are refused? [Clarity, Spec §FR-010, US5]

## Notes

- Review result: 26/26 satisfied after one spec fix (CHK005: FR-005 now requires the research-tools-off configure).
- `/speckit-implement` reads this state; it does not change the markers.
