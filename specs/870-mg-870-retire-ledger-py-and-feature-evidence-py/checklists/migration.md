# Migration Requirements Quality Checklist: Retire ledger.py, feature_evidence.py and their Python harnesses

**Purpose**: Unit tests for the requirements of MG-870 (migration completeness, parity and fixtures, test-name
stability, guard and docs, portability and privacy)
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Are all eleven deleted files named individually, so the deletion set is unambiguous? [Completeness, Spec §Context, FR-001]
- [ ] CHK002 Are all callers of the deleted scripts enumerated by kind (CTest registrations, CMake drivers, gate, printed hints, docs)? [Completeness, Spec §FR-001, FR-005, FR-008]
- [ ] CHK003 Are the ledger.py commands that are ported and the ones deliberately not ported both stated? [Completeness, Spec §FR-002]
- [ ] CHK004 Is the behaviour of each new command (current, real, summary) specified for success, refusal and usage errors? [Completeness, contracts/mg-ledger-commands.md]
- [ ] CHK005 Is the content of the parity record specified (pinned commit, per-set counts, differences, coverage map, times, log hashes)? [Completeness, Spec §FR-004, FR-006, FR-012, FR-013]

## Requirement Clarity

- [ ] CHK006 Are "fixture", "pinned ledger", "normalized output" and "parity record" defined before use? [Clarity, Spec §Context]
- [ ] CHK007 Is it clear which commit the fixtures are pinned to and when that pin may move? [Clarity, Spec §Assumptions]
- [ ] CHK008 Is the rule for changing a fixture after the feature lands stated? [Clarity, Spec §FR-014]
- [ ] CHK009 Is it clear which texts change to mg_ledger (printed hints, docs) and which stay historical (record and manifest text)? [Clarity, Spec §Clarifications, FR-008]

## Requirement Consistency

- [ ] CHK010 Do the plan entry acceptance, FR-005/FR-006/FR-007 and SC-003 agree on the test-name list (all base names kept, one added)? [Consistency, Spec §US3, SC-003]
- [ ] CHK011 Is the part A / part B split consistent across Context, Clarifications, FR-009, FR-010 and the plan entry? [Consistency, Spec §Context]
- [ ] CHK012 Do the spec and contract agree on the output of `current` and `real` (printed text, exit codes)? [Consistency, Spec §US1, contracts]

## Acceptance Criteria Quality

- [ ] CHK013 Are the success criteria countable (0 files, 100% cases, 0 removed and 1 added name, 0 Python processes)? [Measurability, Spec §SC-001..SC-006]
- [ ] CHK014 Is the run-time criterion measurable with both times recorded? [Measurability, Spec §SC-006, FR-013]
- [ ] CHK015 Does every user story have Given/When/Then scenarios and an independent test? [Acceptance Criteria, Spec §US1-US4]

## Scenario and Edge Case Coverage

- [ ] CHK016 Is the failure path covered (a case that differs from its fixture, a missing fixture)? [Coverage, Spec §US2]
- [ ] CHK017 Are machine-dependent output and line-ending differences addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK018 Is the fate of part B scripts that still call ledger.py specified (refusal, exit code, message)? [Edge Case, Spec §FR-010]
- [ ] CHK019 Is coverage of each deleted Python test method required (case or stated reason), so no check is lost silently? [Coverage, Spec §FR-006]

## Non-Functional Requirements

- [ ] CHK020 Is the portable rule stated (standard C++20, CMake, CTest; no Windows-only calls, cmd or powershell; Qt-free)? [Non-Functional, Spec §FR-011]
- [ ] CHK021 Are offline and cost rules stated (zero outbound connections, no download, 0 USD)? [Non-Functional, Spec §FR-011, Clarifications]
- [ ] CHK022 Are privacy rules for fixtures and evidence stated (no credentials, no user home paths, normalized paths)? [Privacy, Spec §FR-012, Context]
- [ ] CHK023 Is a per-test timeout stated? [Non-Functional, Spec §FR-013]

## Dependencies and Assumptions

- [ ] CHK024 Are dependencies (MG-869, MG-651/652, MG-838..842) and the reserved ids (MG-871/872, MG-873) named? [Dependency, Spec §Context, Assumptions]
- [ ] CHK025 Is the history-rewrite assumption (local evidence, failures fixed on main by another change) stated with its effect on the acceptance? [Assumption, Spec §Assumptions, SC-004]
- [ ] CHK026 Are the reversible lead decisions (split, engineering amendment, pinned commit, round6_amend_sequence cases) recorded as such? [Traceability, Spec §Context, Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
