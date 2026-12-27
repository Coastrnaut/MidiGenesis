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
- [x] CHK028 Which public page names this behaviour, and does it change with this feature? (open: added by the record builder, PM rule of 2026-12-23; a reader answers it) -> right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 23 (reader EE at 4af90482cd): docs/cli/README.md:4768-4776 and :3716, no change; both stay true (renumbered from a second CHK021, reader QQ)

## Locked bars and a plan carried as text (2026-12-23)

- [x] CHK021 - Is it stated in one rule whose plan and whose locks the merged version carries? [Completeness, Spec §FR-008, Clarifications] -> right, reader QQ at 0d91772b89 (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-qq-verdicts.md): spec.md:168-170 (FR-008), one rule, the target's plan and locks; contracts/plan-comparison.md:15
- [x] CHK022 - Is it stated what happens to a lock that only the incoming side has, so that it is not lost silently? [Completeness, Spec §FR-008, §Edge Cases] -> right, reader QQ (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-qq-verdicts.md): spec.md:169 and :133, the lock is not taken over and the merge report names it
- [x] CHK023 - Is "the plan of a side" defined for a song that has its plan only as text, also when that text cannot be read? [Clarity, Spec §FR-009, §Key Entities, §Edge Cases] -> right, reader QQ (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-qq-verdicts.md): spec.md:171-172 (FR-009), :178 (Key Entities), :31-33 and :132
- [x] CHK024 - Are the points in time of the lock (never, before, after the drafts) and both kinds of song covered by scenarios and by a count? [Coverage, Spec §US4, §SC-005] -> right, reader QQ (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-qq-verdicts.md): spec.md:112-118 (scenarios 1-3, both kinds of song) and :193-194 (SC-005)
- [x] CHK025 - Is the difference between locking bars and editing a note by hand stated for applying a changed plan? [Consistency, Spec §FR-010, §Edge Cases] -> wrong, reader QQ (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-qq-verdicts.md): FR-010 and contract 7 had no exception for a note edited by hand or a song with no stored plan (mgl_compile_guard.cpp:21-22); repaired in QQ's words, open for a second look -> second look wrong, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): the code also asks for --replace when words are fitted to the melody (mgl_compile_guard.cpp:23-24, studio_plan.cpp:407; README:3561-3562); FR-010, contract 7 and the clarification now name all three conditions; open for another look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-010 (spec.md:174-176), clarification (:34-36) and contract 7 (:18-19) name the same three conditions as mgl_compile_guard.cpp:21-24: plan attached, no note edited by hand, no fitted words. The public page docs/cli/README.md:3560-3563 agrees.
- [x] CHK026 - Do FR-008 and the refusal of changes to locked material (FR-006) agree with the contract's points 4, 6 and 7? [Consistency, Contract] -> wrong, reader QQ (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-qq-verdicts.md): only bar locks are `region_lock:<id>` (selective_merge.cpp:944), the others `lock:<kind>:<id>` (:599-617); clarification and contract 6 repaired, open for a second look -> second look wrong, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): data-model.md:9-10 gave only region_lock:<id>; now the wording of contract 6, with both_changed; open for another look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): data-model.md:9-11 has the wording of contract 6 (:15-17) and the reason both_changed; FR-006/FR-008 (spec.md:164, :169-171) say the same as points 4, 6 and 7. Note: contract 6 gives only lock_not_merged; "(or both_changed)" would complete it.
- [x] CHK027 - Which public page names this behaviour, and does it change with this feature? [Completeness, docs/cli/README.md] -> wrong, reader QQ (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-qq-verdicts.md): README:5094 named only `region_lock:ID`; repaired, open for a second look -> second look right, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): README:5092-5094 names region_lock:ID and lock:KIND:ID with lock_not_merged; :3560-3563 describes plan apply and its locks

## Notes

- Reviewer-owned. `/speckit-implement` reads this checklist and does not change its markers.
