# Study Inputs Checklist: FS-B fullsong study inputs

**Purpose**: Requirements-quality review of MG-1133 (brief pinning, request identity, tool-turn bound, matched prompts, records, defaults identity, no-send tests)
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are all brief file fields listed with type and allowed range? [Completeness, Spec §FR-002]
- [x] CHK002 - Is every refusal of a bad brief given one exit code and a "nothing written, nothing sent" rule? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the rule for giving only some of the four brief options defined? [Completeness, Spec §FR-001]
- [x] CHK004 - Are the records of a study run (brief, seed, form, bound, sentences) all named with their field names? [Completeness, Spec §FR-007]
- [x] CHK005 - Is the moment the brief copy is written (before the first request) stated? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK006 - Is "the same request" defined so that the workflow's song and the harness's windows cannot differ? [Clarity, Spec §FR-003]
- [x] CHK007 - Are the two matched sentences quoted word for word? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is the comparison "matched to the aisong arm" defined by named fields (hash inputs, prompt bytes)? [Clarity, Spec §US4, §Clarifications]
- [x] CHK009 - Is the tool-turn bound defined as requests per attempt, with its range and default? [Clarity, Spec §FR-005]
- [x] CHK010 - Is the genre rule (what a genre clears and keeps) stated? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK011 - Do the user stories, FRs and clarifications use the same exit code for brief refusals? [Consistency]
- [x] CHK012 - Is the aisong comparison described the same way in US4 and the Clarifications (dry run, no send)? [Consistency, Spec §US4]
- [x] CHK013 - Is the `brief_hash` definition in FR-007 the same as in the Clarifications? [Consistency, Spec §FR-007]
- [x] CHK014 - Is `--tool-turns` on the GEN route consistent with MG-1145's existing meaning? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK015 - Does each user story name its test (CTest name and program slot)? [Measurability, Spec §US1-US4]
- [x] CHK016 - Are the success criteria countable (cases, runs, attempts, windows)? [Measurability, Spec §SC-001..005]

## Scenario and Edge Case Coverage

- [x] CHK017 - Is the no-option (legacy) path required to stay byte-identical, with the golden named? [Coverage, Spec §FR-008]
- [x] CHK018 - Are dry runs with a brief covered (validation first, W from the brief's requests)? [Coverage, Spec §Edge Cases]
- [x] CHK019 - Are prompt bytes needing JSON escaping addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK020 - Are the role list limits (count) given for the brief's `roles`? [Edge Case, Gap]

## Non-Functional, Dependencies and Assumptions

- [x] CHK021 - Do the tests forbid key files, providers and transports? [Non-Functional, Spec §FR-009]
- [x] CHK022 - Is the split-out `--context` work recorded as out of scope with its reason? [Assumption, Spec §Assumptions]
- [x] CHK023 - Are the predecessor contracts used (MG-1127 strict options, mock scripts, golden) named? [Dependency, Spec §Input]

## Notes

- `/speckit-implement` reads these markers and does not change them.
