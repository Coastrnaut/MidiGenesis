# Build Requirements Quality Checklist: Batch and script mode (MG-697)

**Purpose**: Unit tests for the requirements of `studio run` / `studio replay` before implementation
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are both commands' options, hosts and modes (`--project`, `--input`) specified? [Completeness, Spec §FR-001]
- [x] CHK002 - Is every field of the transcript header, line record and summary listed? [Completeness, Spec §FR-008]
- [x] CHK003 - Are the pre-checks that run before the first line enumerated with their error codes and exit codes? [Completeness, Spec §Edge Cases]
- [x] CHK004 - Is the behaviour defined when the transcript was recorded without `--seed`/`--clock` and is replayed? [Gap, Spec §FR-010]
- [x] CHK005 - Is it specified whether the transcript is written when the run is refused before the first line? [Gap, Spec §FR-009]
- [x] CHK006 - Are the evidence logs this feature produces named? [Completeness, Plan §Constitution V]

## Requirement Clarity

- [x] CHK007 - Is the `$ref` syntax (numbering base, path syntax, array indexing, exact-object form) unambiguous? [Clarity, Spec §FR-003]
- [x] CHK008 - Is "one commit" defined precisely (one new version on the target, kind, content equal to the draft head)? [Clarity, Spec §FR-005]
- [x] CHK009 - Is the draft branch naming rule and collision handling defined? [Clarity, Spec §Key Entities]
- [x] CHK010 - Is "line identity" defined by the exact fields compared? [Clarity, Spec §FR-010]
- [x] CHK011 - Is the source of "provider labels" in a line record defined for commands that report no provider? [Clarity, Spec §FR-008]

## Requirement Consistency

- [x] CHK012 - Is the exit code of a failing run consistent between FR-007, US1 scenarios 2/3/5 and the contract? [Consistency]
- [x] CHK013 - Are the replay refusal codes consistent between spec FR-010/FR-011, US3 and the contract? [Consistency]
- [x] CHK014 - Do the clarifications (format, provider lines, kill recovery, nesting, offline) agree with the FRs and edge cases without contradiction? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK015 - Does every success criterion name its test and a measurable threshold? [Measurability, Spec §SC-001..SC-005]
- [x] CHK016 - Are the kill census dimensions (24 songs, kill points, failing positions, per-line baseline) quantified so the run count is known? [Measurability, Spec §US4]
- [x] CHK017 - Is every user story given Given/When/Then scenarios? [Acceptance Criteria]

## Scenario Coverage

- [x] CHK018 - Are alternate flows (non-atomic, continue-on-error, no-change script, dry run) covered? [Coverage, Spec §US1]
- [x] CHK019 - Is the concurrent-writer (stale target) case covered? [Coverage, Spec §US1 sc.6]
- [x] CHK020 - Is recovery after a kill (reopen, rerun) specified? [Coverage, Recovery, Spec §US4]

## Edge Case Coverage

- [x] CHK021 - Are size limits, empty scripts, blank lines and non-object lines covered? [Edge Case, Spec §Edge Cases]
- [x] CHK022 - Is a line that names a branch other than the target in atomic mode covered? [Edge Case]
- [x] CHK023 - Is the transcript output refused inside the project / existing / missing folder before any line? [Edge Case, Spec §FR-009]

## Non-Functional Requirements

- [x] CHK024 - Are offline, zero-outbound and 0 USD rules stated, including the no-silent-switch and no-resend rules for future provider lines? [Non-Functional, Spec §FR-012]
- [x] CHK025 - Is the Qt-free boundary of the command library stated? [Non-Functional, Spec §FR-014]
- [x] CHK026 - Is the privacy content of the transcript (no user paths, no credentials) stated? [Non-Functional, Gap]
- [x] CHK027 - Is a time bound for the kill census stated? [Non-Functional, Plan §Performance Goals]

## Dependencies & Assumptions

- [x] CHK028 - Are predecessor features and the reused workspace operations named? [Dependency, Spec §Assumptions]
- [x] CHK029 - Is the assumption that the preset is not known to the binary documented with where it is recorded instead? [Assumption, Spec §Assumptions]
- [x] CHK030 - Is relative path resolution for file parameters inside lines stated? [Assumption, Spec §Assumptions]
