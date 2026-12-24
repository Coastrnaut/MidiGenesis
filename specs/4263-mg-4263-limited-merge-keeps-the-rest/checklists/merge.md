# Merge Requirements Checklist: A merge limited to a track or bars keeps the rest of the draft mergeable

**Purpose**: Requirements quality ("unit tests for English") of the storage rule, the reply fields, the older-workspace
reconstruction, decided items, cleanup and locks
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/merge-rest.md](../contracts/merge-rest.md)

**Ownership**: `[x]` means a reviewer who did not write the spec judged the requirement-quality item met; it does not
mean the work is done. Every box stays open until that reader judges it (rule of 2026-12-22 21:00).

## Requirement Completeness

- [x] CHK001 - Is it defined exactly when a limited merge "leaves something behind" (which comparison, which items count)? [Completeness, Spec §FR-001, Assumptions] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:216-219 (compared with a whole merge; kinds listed) and the first assumption
- [x] CHK002 - Are the requirements for a limited merge that takes nothing, and one that takes everything, both stated? [Completeness, Spec §FR-003, Edge Cases] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:201-202, FR-003, FR-014
- [x] CHK003 - Does the spec say what each limited merge must remember (both versions, the settled items), and what an undo or a restore does to that memory, including which undone merges are left to MG-4371? [Completeness, Spec §FR-002, §FR-006, §FR-015] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:44-48, :204-205, FR-015, Key Entities "Record"
- [x] CHK004 - Are requirements given for every door that merges: command line, window, MCP tools, proposals, promotion with a scope, partial acceptance? [Completeness, Spec §Input, Plan §Callers] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): Input names command line, window, MCP tools, proposals, promotion; partial acceptance FR-013 and Assumptions; the callers' table in research.md
- [x] CHK005 - Is the cleanup requirement complete for both the automatic offer and a removal on purpose? [Completeness, Spec §FR-013] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-013, clarifications :26, :39-40

## Requirement Clarity

- [x] CHK006 - Is it defined when a settled item counts as changed since, for the draft and for the target? [Clarity, Spec §FR-002, §FR-006] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-002 (draft version at that merge), FR-006
- [x] CHK007 - Are the reasons `outside_scope`, `earlier_partial`, `unclear` and `decided_earlier` each defined with when they apply? [Clarity, Spec §FR-004, §FR-006, §FR-007] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): outside_scope FR-004, earlier_partial and unclear FR-007, decided earlier FR-006; contracts/merge-rest.md gives each
- [x] CHK008 - Is "the three versions do not give a clear answer" defined with concrete cases? [Clarity, Spec §Clarifications, §FR-007] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:27 and :247-248 (two concrete cases)
- [x] CHK009 - Is "names what stays in the draft (tracks, bars)" specified to the level of single items and a summary? [Clarity, Spec §FR-004, Contract] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-004 "each change ... by track and bars"; the contract's `left_out` note:<id> and summary `rest`
- [x] CHK010 - Is "the real reason" for a missing track or bars stated as a named refusal with its wording? [Clarity, Spec §FR-005, Contract] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): contract: ws.merge.scope, exit 2, two sentences; the same words in merge_action.cpp:201 and :208

## Requirement Consistency

- [x] CHK011 - Are FR-006 (decided items not asked) and US4 scenario 4 (leaving an `earlier_partial` item out counts as decided) consistent in what is stored? [Consistency, Spec §FR-006, §FR-008] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-006 and FR-008 store the same kind of entry; US4-4 agrees
- [x] CHK012 - Are MG-4159's rules (nothing_taken, keep current as a decision) consistent with a partial merge that only decides conflicts? [Consistency, Spec §FR-003, MG-4159 FR-006] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): MG-4159 FR-006 ("keep current" is a decision and is written) agrees with FR-003 and US3-4
- [x] CHK013 - Does "conflicts resolved for the target count as decided, not left out" hold the same in the window and on the command line? [Consistency, Spec §US3, §FR-008] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-006 speaks of every answer without naming a door; FR-008 adds only the window's row

## Acceptance Criteria Quality

- [x] CHK014 - Can SC-001..SC-009 each be measured on a fixed planted workspace without listening? [Measurability, Spec §SC] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): SC-001 to SC-009 are counts on planted or made-up songs
- [x] CHK015 - Does each planted fault of SC-007 map to one acceptance scenario that it must make fail? [Traceability, Spec §SC-007] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): five faults: parent rule US1-1, empty names US2-1, older check US4-1, decided asked US3-1, cleanup US5-3

## Scenario Coverage

- [x] CHK016 - Are chains of limited merges (track, then bars, then a newer draft) with old and new records mixed covered by a scenario? [Coverage, Spec §Edge Cases, §SC-002] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): edge spec.md:195-196 and SC-002
- [x] CHK017 - Is the case "the person changed a rest item on the target since" covered for both new and older records? [Coverage, Spec §US4 s2, §FR-002] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): new record US1-6 and FR-002; older record US4-2
- [x] CHK018 - Is the case of a decided item that the draft changes again covered? [Coverage, Spec §US3 s2] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): US3-2, FR-006
- [x] CHK019 - Are the places that show "merged" listed with what each must show, including where none exists today? [Coverage, Spec §FR-009, Research §Point 6] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-009 lists the places; research.md:36-49 says per place what it shows, and that no ahead/behind figure exists

## Edge Case Coverage

- [x] CHK020 - Is a rest item in a locked part of the target addressed (refused as in any merge)? [Edge Case, Spec §FR-010] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:197-200, FR-010
- [x] CHK021 - Are unreadable versions in the reconstruction addressed? [Edge Case, Spec §Clarifications] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:27, :47, :247-248, FR-016
- [x] CHK022 - Is it stated whether the memory of limited merges has a size limit? [Gap, Data model] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): data-model.md: "no separate limit"

## Non-Functional Requirements

- [x] CHK023 - Is backward compatibility stated as a testable requirement (older programs open and merge) and not only as an assumption? [Non-Functional, Spec §FR-011] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-011 is a MUST (its criterion was missing; SC-010 added under the requirements box)
- [x] CHK024 - Are privacy limits of the memory of limited merges (no notes, no text, not exported) stated and checkable? [Non-Functional, Spec §FR-012] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:203, FR-012; each can be checked in the files
- [x] CHK025 - Is the plan-detach finding for the existing memory of merged versions stated as named, not silently changed? [Consistency, Spec §FR-012, Plan §D5] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-012 names merge.numbers and the lead's ruling; plan.md D5 agrees

## Requirements of the third clarification round

- [x] CHK028 - Is it stated by which number a settled track or note is known when main and the draft count differently, and when the draft does not have it? [Clarity, Spec §Clarifications, §FR-002] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:46 and FR-002, US1-9
- [x] CHK029 - Are the requirements the same for a merge of main into the draft and for a merge after it? [Consistency, Spec §FR-002, §FR-015] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-002, FR-015, US1-8
- [x] CHK030 - Is it stated what a limited merge without the memory means, and what happens when its versions cannot be read? [Completeness, Spec §FR-016] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-016 and spec.md:47
- [x] CHK031 - Is it stated for every answer, and for a draft that also set or cleared a lock, that a finished merge is not offered again? [Coverage, Spec §FR-003] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-003, US3-4
- [x] CHK032 - Is the proof that no other order of merges loses work measurable (number of made-up songs, what counts as a loss, time)? [Measurability, Spec §SC-009] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): SC-009 (400 songs, losses defined, 60 seconds)
- [x] CHK033 - Which public page names this behaviour, and does it change with this feature? [Completeness, docs/cli/README.md, docs/guides/professional.md] -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): README:5087 said a merge with every question kept is refused (it is written when answered, merge_action.cpp:248, :265); professional.md:153-156 said both branches are always parents (one parent when something stays behind, merge_action.cpp:61); both repaired; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): docs/cli/README.md:5086-5088 now says that a merge answered with keep_current is written; docs/guides/professional.md:154-156 has \"or with only the current one when something stays behind\", and :1060-1066 says the same in the next paragraph. README:5100-5106 describes the later merge, undo and older merges as FR-002, 006, 007 and 015.

## Dependencies & Assumptions

- [x] CHK026 - Is the dependency on MG-508 and MG-3559 behaviour stated, with what changes for each? [Dependency, Spec §Assumptions, Research §Precedent] -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md said a partial acceptance (MG-508) writes no record of its own, research.md:33 "gains merge.decided"; research.md now "writes no record of its own", and the Assumptions say MG-3559's list stays beside this feature's memory; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): spec.md:315-317: MG-508 records one parent and writes no record of its own, with the effect on a later merge; MG-3559's list stays beside this feature's memory. research.md:33 (\"writes no record of its own\") and plan.md:207 say the same.
- [x] CHK027 - Is the assumption that collaborative mode merges whole songs validated or marked as an assumption? [Assumption, Spec §Assumptions] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:316 (collaborative mode unchanged); checked at collaborative_mode.cpp:224 in research.md:34

## Notes

- Generated by /speckit-checklist on 2026-12-23, CHK028 to CHK033 and the new subjects of CHK003 and CHK006 on the same day
  after the second independent reader; boxes open for a reader. `/speckit-implement` reads checklist state but
  does not change markers.
