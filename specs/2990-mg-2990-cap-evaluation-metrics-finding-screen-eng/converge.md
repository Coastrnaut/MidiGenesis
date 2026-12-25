# Converge MG-2990
Date: 2026-12-24 · Branch: feat/group-21-roles (slot-8) · Outcome: library part built, tests green; the screen is a studio split

| ID | Entry-point caller | Test | Gap |
|----|----|----|----|
| FR-001 | `orchestration/agent_findings.cpp:466` `anchorText` ("TRACK, bar N (recorded at revision R)") | backlog.mg_2990.ac01_anchor_fix_removed | no product caller: the findings screen (studio window slot) will call it |
| FR-002/003, SC-001 | `agent_findings.cpp:512` `findingFixStatus` (present, partly removed, removed at the earliest revision, cannot tell; 500-version walk) | same | as FR-001 |
| FR-004/006 | read only; no metric runs | same | - |
| FR-005 | the findings view text is unchanged (checked) | same | - |
| SC-002 | planted head-blind status rejected | backlog.mg_2990.ac01_planted | - |
| SC-003 | 64 findings x 51 versions < 1 s | backlog.mg_2990.ac01_anchor_fix_removed | - |

```
PATH   library only; the window path is the studio findings screen (split for the studio window slot, no id yet)
INPUT  a finding on Bass bar 6 citing one note; later the person deletes that note
SEES   "Bass, bar 6 (recorded at revision R8): fact removed at revision D8: cited note 12 no longer present"
STORED nothing
KILL   not applicable
NOT    an edit to another track: "fact present", anchor unchanged
TEST   backlog.mg_2990.ac01_anchor_fix_removed (library call)
```
Visible text: the four status sentences are new text; they wait for owner before a screen shows them.
Plant: planted-2990-head-blind.patch. Red: backlog.mg_2990.ac01_anchor_fix_removed (3 failures) and ac01_planted ('the real status agrees with the head') in C:/GIT/MidiGenesis-tmp/slot8-g21/plants/red-A-ctest.log. Green after revert: C:/GIT/MidiGenesis-tmp/slot8-g21/plants/green-ctest.log (27 of 27, 12-25). Plants applied together in one build with the others of group 21 (disjoint files; C:/GIT/MidiGenesis-tmp/slot8-g21/plants/red-A.patch).
