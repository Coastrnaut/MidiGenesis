# Approval Provenance and Display Requirements Checklist: MG-4147

**Purpose**: Unit tests for the requirements of MG-4147 (which approvals name their draft, what the two commands show)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/revision-draft.md](../contracts/revision-draft.md)

Ownership: `[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are all approval paths that accept a stored draft listed (Approve in full and partial acceptance, with their callers)? [Completeness, Spec §Input, §Assumptions]
- [x] CHK002 - Are the shown field names and value types specified for both commands? [Completeness, Spec §FR-003, §FR-004, contracts/revision-draft.md]
- [x] CHK003 - Is the output for versions without a draft specified (no draft keys)? [Completeness, Spec §FR-003]
- [x] CHK004 - Is the case of an unreadable draft record specified? [Edge Case, Spec §Edge Cases, §Clarifications]

## Requirement Clarity

- [x] CHK005 - Is "edited" defined by a decidable rule (approved content differs from the draft's)? [Clarity, Spec §Clarifications Q2]
- [x] CHK006 - Is "after reopening with transcripts off" defined so that it can be tested? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is the partial scenario written so that edited = yes follows (a draft in two bars, one bar accepted)? [Clarity, Spec §US1]

## Requirement Consistency

- [x] CHK008 - Is the exclusion of candidate-list approvals (no draft version) consistent with MG-4146's handling of them? [Consistency, Spec §Assumptions]
- [x] CHK009 - Do the spec's edge case and the data model agree that `draft_model` is left out when the draft names no model? [Consistency, data-model.md]

## Acceptance Criteria Quality

- [x] CHK010 - Are the success criteria countable (2 of 2 paths, byte-identical output after reopening)? [Measurability, Spec §SC-001..SC-003]
- [x] CHK011 - Is a planted fault named for every AC, including AC-3? [Measurability, Spec §SC-004]

## Scenario Coverage

- [x] CHK012 - Is a test on the person's way named for each AC? [Coverage, Spec §Clarifications Q6]
- [x] CHK013 - Are paths that reuse Approve or partial acceptance (workbench Accept, guided mode, change walk, A/B dock) addressed? [Coverage, Spec §Assumptions]
- [x] CHK014 - Is a refused approval (stale, hash mismatch) covered with "stores nothing"? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [x] CHK015 - Are offline operation and "old approvals never rewritten" stated? [Non-Functional, Spec §FR-006]
- [x] CHK016 - Are the dependencies (MG-2887, MG-378, MG-508, MG-690) and the excluded areas (undo, candidate store) documented? [Dependency, Spec §Input, §Assumptions]

## Notes

- Judged item by item on 2026-12-22 against spec.md, plan.md, data-model.md and the contract. CHK011 failed at first (no
  fault named for AC-3) and was fixed in SC-004 before ticking.
- `/speckit-implement` reads these markers and does not change them.
