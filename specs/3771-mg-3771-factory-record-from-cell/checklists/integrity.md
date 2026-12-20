# Record Integrity and Safety Checklist: Factory record from-cell (MG-3771)

**Purpose**: Unit tests for the requirements on record integrity and safety (refusals write nothing, fallbacks marked,
no send, no secret, records usable by post and deliver)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is every header field of the mg.factory.song/2 record given an explicit source in the run's files? [Completeness, Spec §FR-002]
- [x] CHK002 - Is every refusal condition named together with its diagnostic code and exit status? [Completeness, Spec §FR-004, §FR-005, contracts/cli.md]
- [x] CHK003 - Is the behaviour after a partial write failure specified (what is removed, what is kept)? [Completeness, Spec §FR-011]
- [x] CHK004 - Are the runner's new recorded facts (run id, build block, gate ref) specified with their formats and when they are written? [Completeness, Spec §FR-008, §FR-009, data-model.md]
- [x] CHK005 - Is a fallback defined for every field that older run folders may lack, including the reply time? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK006 - Are "voided" and "plugin-loaded" defined by the exact recorded fields tested? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is "latest attempt" defined unambiguously (highest attempt number, no silent pick of an earlier one)? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is the format of the from_cell block and of each fallback entry (field and source names) specified? [Clarity, Spec §FR-003, data-model.md]
- [x] CHK009 - Is the run id's format and uniqueness basis stated? [Clarity, Spec §Clarifications, data-model.md]

## Requirement Consistency

- [x] CHK010 - Is the precedence between the attempt's recorded gate and from-cell's --gate-ref consistent between Clarifications, FR-007 and User Story 4? [Consistency]
- [x] CHK011 - Is the result event's data required to match what `factory record event --attempt` produces, so post and deliver read the same shape? [Consistency, Spec §FR-001]
- [x] CHK012 - Is the statement that run.json and the plan hash stay unchanged consistent with the run-id design? [Consistency, Spec §Clarifications, research.md R2]

## Acceptance Criteria Quality

- [x] CHK013 - Can "header fields equal to the run's recorded values" be checked field by field (is the list of compared fields given)? [Measurability, Spec §SC-001]
- [x] CHK014 - Is "nothing is written" on refusal measurable (song folder absent or unchanged)? [Measurability, Spec §SC-002]
- [x] CHK015 - Are the event times compared against named attempt fields? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK016 - Are cells without a system text, existing song folders and rerun attempts (K > 1) covered? [Coverage, Spec §Edge Cases]
- [x] CHK017 - Is the case of an older folder with neither a build block nor an envelope covered? [Coverage, Spec §US4 scenario 5]
- [x] CHK018 - Is the reach of the runner change (plan, run, rerun, interleave, studio run page, detach) stated? [Coverage, Spec §FR-008, §FR-009]

## Non-Functional (safety, privacy)

- [x] CHK019 - Is it required that from-cell sends nothing and starts no program? [Safety, Spec §FR-010, §SC-005]
- [x] CHK020 - Is the no-secret rule for the header and events stated or inherited from the record's existing checks? [Privacy, plan.md Constitution VII]
- [x] CHK021 - Is it stated that gated is never assumed true without a named gate ref? [Honesty, Spec §FR-007, §FR-009]

## Dependencies & Assumptions

- [x] CHK022 - Are the reused predecessors (MG-3659, MG-3689, MG-3654, MG-3653, MG-3656) and the reference script named? [Dependency, Spec header, §Assumptions]
- [x] CHK023 - Is the limitation for sent-brief and api arms documented as a refusal rather than left undefined? [Assumption, Spec §Clarifications, research.md R6]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
