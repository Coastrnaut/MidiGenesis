# Merge-plan Checklist: A new part can be accepted while the song still has its plan

**Purpose**: Review the quality of the requirements for how a merge, promotion or acceptance treats the song's plan (MG-4112)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/plan-comparison.md](../contracts/plan-comparison.md)

**Note**: `[x]` means the reviewer judged the requirement text to meet the criterion; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are all ways of accepting a part alternative named (proposal acceptance, branch merge, studio promotion)? [Completeness, Spec §FR-002]
- [x] CHK002 - Is "the plan of a side" defined independently of its attached or detached state? [Completeness, Spec §Key Entities]
- [x] CHK003 - Is the condition for a plan conflict stated in terms of base, current and incoming sides? [Completeness, Spec §FR-001]
- [x] CHK004 - Is the merged version's plan state after an accepted part specified (detached with a reason when the music changed)? [Completeness, Spec §FR-003]
- [x] CHK005 - Is the proposal's state after the acceptance specified? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK006 - Is "the plan really changed" defined (a different plan, or the plan added or removed)? [Clarity, Spec §FR-001]
- [x] CHK007 - Is the plan question named by what it offers (the target keeps its plan, the one answer)? [Clarity, Spec §FR-004, Clarifications]
- [x] CHK008 - Is "import a plan" tied to a concrete starting state (the current version has its plan attached)? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK009 - Is the rule "plans are never merged" consistent with accepting a part whose plan is only detached? [Consistency, Spec §FR-001, §FR-004]
- [x] CHK010 - Does the contract's case list agree with the spec's edge cases and the research case table? [Consistency, Contract, Research R4]
- [x] CHK011 - Is the merged state rule consistent with MG-4053's rule (same music stays attached)? [Consistency, Spec §Edge Cases, §FR-003]

## Acceptance Criteria Quality

- [x] CHK012 - Are SC-001..SC-004 countable without reading code (ways accepted, questions asked, reads, lists, conflicts)? [Measurability, Spec §SC]
- [x] CHK013 - Is the planted fault named and tied to an acceptance test that must fail with it? [Acceptance, Spec §FR-007, Quickstart]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are the incoming-only, both-sides and plan-removed changes all covered as conflicts? [Coverage, Spec §US2, §Edge Cases]
- [x] CHK015 - Is the case "current compiled another plan, incoming only detached its starting plan" covered? [Edge Case, Spec §Clarifications]
- [x] CHK016 - Are locked material and a stale reviewed head covered as refusals? [Coverage, Spec §FR-006]
- [x] CHK017 - Is a dry run's behaviour specified? [Coverage, Spec §Clarifications, §Edge Cases]
- [x] CHK018 - Is the existing workaround answer's behaviour after the change stated? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [x] CHK019 - Are the person's-way tests described as the command line in process and the studio window offscreen, with no provider and no network? [Non-functional, Spec §FR-007]
- [x] CHK020 - Are the dependency (MG-4053) and "new songs only, no migration" stated? [Dependency, Spec §Input, §Assumptions]
- [x] CHK021 Which public page names this behaviour, and does it change with this feature? (open: added by the record builder, PM rule of 2026-12-23; a reader answers it) -> right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 23 (reader EE at 4af90482cd): docs/cli/README.md:4768-4776 and :3716, no change; both stay true

## Locked bars and a plan carried as text (2026-12-23)

- [ ] CHK021 - Is it stated in one rule whose plan and whose locks the merged version carries? [Completeness, Spec §FR-008, Clarifications]
- [ ] CHK022 - Is it stated what happens to a lock that only the incoming side has, so that it is not lost silently? [Completeness, Spec §FR-008, §Edge Cases]
- [ ] CHK023 - Is "the plan of a side" defined for a song that has its plan only as text, also when that text cannot be read? [Clarity, Spec §FR-009, §Key Entities, §Edge Cases]
- [ ] CHK024 - Are the points in time of the lock (never, before, after the drafts) and both kinds of song covered by scenarios and by a count? [Coverage, Spec §US4, §SC-005]
- [ ] CHK025 - Is the difference between locking bars and editing a note by hand stated for applying a changed plan? [Consistency, Spec §FR-010, §Edge Cases]
- [ ] CHK026 - Do FR-008 and the refusal of changes to locked material (FR-006) agree with the contract's points 4, 6 and 7? [Consistency, Contract]
- [ ] CHK027 - Which public page names this behaviour, and does it change with this feature? [Completeness, docs/cli/README.md]

## Notes

- Reviewer-owned. `/speckit-implement` reads this checklist and does not change its markers.
