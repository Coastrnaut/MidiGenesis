# Converge MG-1311
Date: 2026-12-24 · Branch: feat/group-21-roles (slot-8) · Outcome: part (MG-1311a, US1 library built and green; US2 not built)

| ID | Entry-point caller | Test | Gap |
|----|----|----|----|
| FR-001 | `orchestration/continuation_marks.cpp:19` `continuationMarks` (Kept: profile label, "(mock)", " - model"; New: offline) | backlog.cap_0025.ac01_mark_retained_new_part_offline_conti | no product caller: the take/work list (MG-1311c, GUI split) |
| FR-002 | no switch -> no marks; unreadable origin -> Unknown | same | Unknown is given for an empty profile only; an unreadable record fails listCandidates as a whole |
| FR-003/004 | not built (US2: draft holders of erased words, store `checkpoints()`, Qt test) | - | open; the notice sentence "No saved draft of this song holds the words." is new privacy text and waits for owner |
| FR-005/006 | read only, no provider | same | - |
| FR-007 | GUI splits | - | open |

```
PATH   library only (take review list: MG-1311c)
INPUT  a task assigned to pp_0123456789abcdef with one provider candidate; the person chooses Continue offline (ResumeRouter::switchProvider); one offline candidate
SEES   [Kept "pp_0123456789abcdef - model-x", New "offline"]
STORED nothing (read only)
KILL   not applicable
NOT    a task never continued offline: no marks
TEST   backlog.cap_0025.ac01_mark_retained_new_part_offline_conti
```
Plant: planted-1311-marks-without-switch.patch. Red: backlog.cap_0025.ac01_mark_retained_new_part_offline_conti ('before Continue offline: no marks', 'the other task: no marks') in C:/GIT/MidiGenesis-tmp/slot8-g21/plants/red-A-ctest.log. T012 stays open: PF-3 and PF-4 need US2 (T006-T009), not built. Green after revert: C:/GIT/MidiGenesis-tmp/slot8-g21/plants/green-ctest.log (27 of 27, 12-25). Plants applied together in one build with the others of group 21 (disjoint files; C:/GIT/MidiGenesis-tmp/slot8-g21/plants/red-A.patch).
