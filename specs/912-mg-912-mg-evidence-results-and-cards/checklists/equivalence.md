# Equivalence and requirements-quality checklist: mg_evidence results and cards (MG-912)

**Purpose**: Unit tests for the requirements of the results registry and validity card fold port
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.
`/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 - Is every ported evidence.py function (results_build, results_md, results_write, results_check, fold_e41/e43/e44, validity_fold, validity_summary_md, validity_check, validity_summary_check) covered by a command and requirement? [Completeness, Spec §FR-001..FR-005]
- [x] CHK002 - Is the list of files each command writes or removes (old E-*.json, index.json, cards, summary, temporary folder) stated? [Completeness, Spec §FR-004, §FR-005, Contract]
- [x] CHK003 - Are result schemas named for all commands? [Completeness, Contract]
- [x] CHK004 - Is the decision not to port the Python self-tests stated with what replaces them? [Completeness, Spec Assumptions]

## Requirement Clarity

- [x] CHK005 - Is the JSON form of each written file stated (registry.json indent 2 non-ASCII kept; card-results and index.json indent 1 ASCII)? [Clarity, Spec §FR-010, Research D2, D6]
- [x] CHK006 - Is the renderer call (argv, working folder, environment, parsing, failure classes) specified? [Clarity, Spec §FR-004, §FR-007, Clarifications]
- [x] CHK007 - Is the change of exit semantics for results write/check (Python exit 1 -> outcome) explicit? [Clarity, Spec §FR-001, §FR-002]
- [x] CHK008 - Is `round(x, 6)` and the NaN handling of the E44 fold stated unambiguously? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK009 - Do FR-008 (only the --studio program starts) and the plan's environment approach agree? [Consistency, Spec §FR-008, Plan]
- [x] CHK010 - Are refusal exit codes in FR-007 and the contract the same? [Consistency]
- [x] CHK011 - Is the shared registry routine (FR-003) consistent with MG-911's dependency statement? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [x] CHK012 - Are SC-001..SC-003 countable (planted kinds stated)? [Measurability, Spec §SC-001..SC-003]
- [x] CHK013 - Is "the repository's files unchanged" measurable (copies only)? [Measurability, Spec §SC-005]

## Scenario Coverage

- [x] CHK014 - Are the no-result, planted-fold, refusal and check-break states each an acceptance scenario? [Coverage, Spec §US2]
- [x] CHK015 - Are summary-only check scenarios (ok and stale) covered? [Coverage, Spec §US2-5]

## Edge Case Coverage

- [x] CHK016 - Are a folder without manifest, unreadable JSON, unknown outcomes, null matrix cells, renderer refusal and CRLF pages addressed? [Edge Case, Spec Edge Cases]

## Non-Functional Requirements

- [x] CHK017 - Are no-Qt-link, no-network and offscreen requirements stated? [Non-Functional, Spec §FR-008, Clarifications]
- [x] CHK018 - Is the no-peek input rule stated (synthetic planted results only)? [Non-Functional, Spec §SC-005]

## Dependencies & Assumptions

- [x] CHK019 - Are G1 and MG-901 `clusters_at` dependencies stated, and the studio program's origin (this slot's build)? [Dependency, Spec Input, Assumptions]
- [x] CHK020 - Is the missing renderer timeout stated as an accepted difference? [Assumption, Clarifications]
