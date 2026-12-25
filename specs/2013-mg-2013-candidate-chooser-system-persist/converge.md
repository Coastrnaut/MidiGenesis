# Converge MG-2013
Date: 2026-12-24 · Branch: feat/group-21-roles (slot-8) · Outcome: part 1 (US1) built, test green; part 2 (US2 CLI selection) not built
MG-2010 had not landed in this branch: the shared re-check helper was extracted here as `recheckOnHead` (MG-2010 T004 shape).

| ID | Entry-point caller | Test | Gap |
|----|----|----|----|
| FR-001/002, SC-001 | `orchestration/approval_inbox.cpp:494` `rebaseWaiting` -> `:452` `recheckOnHead` (the body of previewReplacement) | orchestration.candidate_rebase_unrelated | no product caller: the studio inbox refresh will call it (studio window slot split, T011) |
| FR-003 | decides nothing; repeat run stores nothing | same | - |
| FR-004/005, SC-002 | not built (part 2: `midigenesis_ws promote --part/--tracks/--bars`) | - | open |
| SC-003 | previewReplacement behaviour unchanged (actor check then the same helper) | core.approval_inbox (targeted run) | gui.approval_inbox tests not run in the slot (Qt build) |

```
PATH   library only (studio inbox refresh to call it: split)
INPUT  four waiting candidates; the person approves bass@s01, so the others become stale
SEES   Offered replacements for bass@s02 (bar 5) and rhythm@s03 (bar 13); rhythm@s01 (bar 1) refused "write Bass@..."
STORED one replacement record per offered candidate and one outcome per refused one; main unchanged
KILL   repeat run after the first: nothing stored twice (checked by event count)
NOT    a read-only store: nothing recorded
TEST   orchestration.candidate_rebase_unrelated
```
Plant: planted-2013-no-rebase.patch. Red: orchestration.candidate_rebase_unrelated (11 failures, 'three stale siblings re-checked (0)') in C:/GIT/MidiGenesis-tmp/slot8-g21/plants/red-A-ctest.log. Green after revert: C:/GIT/MidiGenesis-tmp/slot8-g21/plants/green-ctest.log (27 of 27, 12-25). Plants applied together in one build with the others of group 21 (disjoint files; C:/GIT/MidiGenesis-tmp/slot8-g21/plants/red-A.patch).
