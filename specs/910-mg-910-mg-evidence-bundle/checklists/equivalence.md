# Equivalence and requirements-quality checklist: mg_evidence bundle and lineage (MG-910)

**Purpose**: Unit tests for the requirements of the bundle, compare and lineage port (equivalence-checklist rows O6,
O7 compare part, O8 lineage)
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.
`/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 - Is every evidence.py function in scope (bundle, canonical, verify, compare_bundles, the compare-mode report, lineage write/query/check) named with its command? [Completeness, Spec §FR-001..FR-008]
- [x] CHK002 - Is the out-of-scope part (clean-room checkout, build and run; selfcheck) stated with where it goes? [Completeness, Spec Input]
- [x] CHK003 - Are the default output locations of every command specified (bundle, manifest, report folder, lineage folder)? [Completeness, Spec §FR-001, §FR-005, §FR-006, Contract]
- [x] CHK004 - Are result schemas named for all six commands? [Completeness, Spec §FR-009, Contract]

## Requirement Clarity

- [x] CHK005 - Is "byte-identical" defined per artefact (zip, manifest, report JSON and Markdown, PROV records) with the exact Python JSON form of each? [Clarity, Spec §FR-001, §FR-005, §FR-006, §FR-012, Research D4]
- [x] CHK006 - Are the declared record-identity fields (host, python) and every value derived from them listed, with how the tests make them equal? [Clarity, Spec §FR-004, Clarifications]
- [x] CHK007 - Is the volatile split (keys, ISO strings, absolute paths, leading-slash strings, 12-significant-digit floats) specified precisely enough to reproduce on non-ASCII text? [Clarity, Spec §FR-002, Clarifications, Research D3]
- [x] CHK008 - Are the zip layout fields (versions, flags, date, attributes, entry order) stated rather than left to "as Python"? [Clarity, Research D1]

## Requirement Consistency

- [x] CHK009 - Do FR-010 (no process start) and the plan's dependencies agree (no proc helper use in this feature)? [Consistency, Spec §FR-010, Plan]
- [x] CHK010 - Are the exit codes in the contract consistent with Python's for every refusal listed in the acceptance scenarios? [Consistency, Spec US1-4, US3-5, Contract]
- [x] CHK011 - Is the root default for `bundle compare` consistent between FR-005, Clarifications and the contract? [Consistency]

## Acceptance Criteria Quality

- [x] CHK012 - Are SC-001..SC-003 countable (minimum numbers of planted kinds stated)? [Measurability, Spec §SC-001..SC-003]
- [x] CHK013 - Do the CTest names in SC-004 match the plan's row for O6/O8? [Traceability, Spec §SC-004]

## Scenario Coverage

- [x] CHK014 - Does each equivalence-checklist planted case have a matching acceptance scenario (changed file in a bundle; identical pair; one content byte; volatile-only difference; broken lineage link)? [Coverage, Spec US1-US3, equivalence-checklist §5.2 O6-O8]
- [x] CHK015 - Are the planted outbound-connection case of O6 and the release cases of O8 explicitly assigned elsewhere (selfcheck in MG-908, release in the orchestration group)? [Coverage, Gap]

## Edge Case Coverage

- [x] CHK016 - Are non-UTF-8 files, invalid JSON, blank JSON lines, CRLF text, excluded file names, non-ASCII names and the zip64 limit addressed? [Edge Case, Spec Edge Cases]
- [x] CHK017 - Is an empty lineage folder's outcome specified? [Edge Case, Spec Edge Cases]

## Non-Functional Requirements

- [x] CHK018 - Are the no-Qt, no-network and no-process constraints stated as requirements? [Non-Functional, Spec §FR-010]
- [x] CHK019 - Is the no-peek input rule (D/S/P only; never the holdout, its backup or registered inputs) stated as a success criterion? [Non-Functional, Spec §SC-005, §FR-011]

## Dependencies & Assumptions

- [x] CHK020 - Is the G1 dependency (merged before implementation) and the additive change to its writer stated? [Dependency, Spec Assumptions, Plan Complexity]
- [x] CHK021 - Is the Python oracle's lifetime (removed with the Python) stated? [Assumption, Spec §FR-011]
