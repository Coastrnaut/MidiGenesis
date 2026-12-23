# Merge Requirements Checklist: A merge limited to a track or bars keeps the rest of the draft mergeable

**Purpose**: Requirements quality ("unit tests for English") of the storage rule, the reply fields, the older-workspace
reconstruction, decided items, cleanup and locks
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/merge-rest.md](../contracts/merge-rest.md)

**Ownership**: `[x]` means a reviewer who did not write the spec judged the requirement-quality item met; it does not
mean the work is done. Every box stays open until that reader judges it (rule of 2026-12-22 21:00).

## Requirement Completeness

- [ ] CHK001 - Is it defined exactly when a limited merge "leaves something behind" (which comparison, which items count)? [Completeness, Spec §FR-001, Assumptions]
- [ ] CHK002 - Are the requirements for a limited merge that takes nothing, and one that takes everything, both stated? [Completeness, Spec §FR-003, Edge Cases]
- [ ] CHK003 - Does the spec say what each limited merge must remember (both versions, the settled items), and what an undo or a restore does to that memory, including which undone merges are left to MG-4371? [Completeness, Spec §FR-002, §FR-006, §FR-015]
- [ ] CHK004 - Are requirements given for every door that merges: command line, window, MCP tools, proposals, promotion with a scope, partial acceptance? [Completeness, Spec §Input, Plan §Callers]
- [ ] CHK005 - Is the cleanup requirement complete for both the automatic offer and a removal on purpose? [Completeness, Spec §FR-013]

## Requirement Clarity

- [ ] CHK006 - Is it defined when a settled item counts as changed since, for the draft and for the target? [Clarity, Spec §FR-002, §FR-006]
- [ ] CHK007 - Are the reasons `outside_scope`, `earlier_partial`, `unclear` and `decided_earlier` each defined with when they apply? [Clarity, Spec §FR-004, §FR-006, §FR-007]
- [ ] CHK008 - Is "the three versions do not give a clear answer" defined with concrete cases? [Clarity, Spec §Clarifications, §FR-007]
- [ ] CHK009 - Is "names what stays in the draft (tracks, bars)" specified to the level of single items and a summary? [Clarity, Spec §FR-004, Contract]
- [ ] CHK010 - Is "the real reason" for a missing track or bars stated as a named refusal with its wording? [Clarity, Spec §FR-005, Contract]

## Requirement Consistency

- [ ] CHK011 - Are FR-006 (decided items not asked) and US4 scenario 4 (leaving an `earlier_partial` item out counts as decided) consistent in what is stored? [Consistency, Spec §FR-006, §FR-008]
- [ ] CHK012 - Are MG-4159's rules (nothing_taken, keep current as a decision) consistent with a partial merge that only decides conflicts? [Consistency, Spec §FR-003, MG-4159 FR-006]
- [ ] CHK013 - Does "conflicts resolved for the target count as decided, not left out" hold the same in the window and on the command line? [Consistency, Spec §US3, §FR-008]

## Acceptance Criteria Quality

- [ ] CHK014 - Can SC-001..SC-009 each be measured on a fixed planted workspace without listening? [Measurability, Spec §SC]
- [ ] CHK015 - Does each planted fault of SC-007 map to one acceptance scenario that it must make fail? [Traceability, Spec §SC-007]

## Scenario Coverage

- [ ] CHK016 - Are chains of limited merges (track, then bars, then a newer draft) with old and new records mixed covered by a scenario? [Coverage, Spec §Edge Cases, §SC-002]
- [ ] CHK017 - Is the case "the person changed a rest item on the target since" covered for both new and older records? [Coverage, Spec §US4 s2, §FR-002]
- [ ] CHK018 - Is the case of a decided item that the draft changes again covered? [Coverage, Spec §US3 s2]
- [ ] CHK019 - Are the places that show "merged" listed with what each must show, including where none exists today? [Coverage, Spec §FR-009, Research §Point 6]

## Edge Case Coverage

- [ ] CHK020 - Is a rest item in a locked part of the target addressed (refused as in any merge)? [Edge Case, Spec §FR-010]
- [ ] CHK021 - Are unreadable versions in the reconstruction addressed? [Edge Case, Spec §Clarifications]
- [ ] CHK022 - Is it stated whether the memory of limited merges has a size limit? [Gap, Data model]

## Non-Functional Requirements

- [ ] CHK023 - Is backward compatibility stated as a testable requirement (older programs open and merge) and not only as an assumption? [Non-Functional, Spec §FR-011]
- [ ] CHK024 - Are privacy limits of the memory of limited merges (no notes, no text, not exported) stated and checkable? [Non-Functional, Spec §FR-012]
- [ ] CHK025 - Is the plan-detach finding for the existing memory of merged versions stated as named, not silently changed? [Consistency, Spec §FR-012, Plan §D5]

## Requirements of the third clarification round

- [ ] CHK028 - Is it stated by which number a settled track or note is known when main and the draft count differently, and when the draft does not have it? [Clarity, Spec §Clarifications, §FR-002]
- [ ] CHK029 - Are the requirements the same for a merge of main into the draft and for a merge after it? [Consistency, Spec §FR-002, §FR-015]
- [ ] CHK030 - Is it stated what a limited merge without the memory means, and what happens when its versions cannot be read? [Completeness, Spec §FR-016]
- [ ] CHK031 - Is it stated for every answer, and for a draft that also set or cleared a lock, that a finished merge is not offered again? [Coverage, Spec §FR-003]
- [ ] CHK032 - Is the proof that no other order of merges loses work measurable (number of made-up songs, what counts as a loss, time)? [Measurability, Spec §SC-009]
- [ ] CHK033 - Which public page names this behaviour, and does it change with this feature? [Completeness, docs/cli/README.md, docs/guides/professional.md]

## Dependencies & Assumptions

- [ ] CHK026 - Is the dependency on MG-508 and MG-3559 behaviour stated, with what changes for each? [Dependency, Spec §Assumptions, Research §Precedent]
- [ ] CHK027 - Is the assumption that collaborative mode merges whole songs validated or marked as an assumption? [Assumption, Spec §Assumptions]

## Notes

- Generated by /speckit-checklist on 2026-12-23, CHK028 to CHK033 and the new subjects of CHK003 and CHK006 on the same day
  after the second independent reader; boxes open for a reader. `/speckit-implement` reads checklist state but
  does not change markers.
