# Converge MG-3493
Date: 2026-12-24 · Branch: feat/group-21-roles (slot-8) · Outcome: built, tests green; reach gap below
Ruling (lead, R168): an unknown role is denied.

| ID | Entry-point caller | Test | Gap |
|----|----|----|----|
| FR-001 | `shell/findings_repair.h` `RepairRequester`, 3-argument `requestRepair` `shell/findings_repair.cpp:187` | backlog.mg3493.ac01 | no product caller names a requester yet: the studio and CLI repair still call the 2-argument path |
| FR-002/003, SC-001 | `findings_repair.cpp:188-191` refuses an unknown role or one that does not propose changes with `repair.not_permitted` before any copy | backlog.mg3493.ac01 | - |
| FR-004, SC-002 | permitted role -> the 2-argument path | backlog.mg3493.ac02 | - |
| FR-005, SC-003 | 2-argument path unchanged | backlog.mg3493.ac02 | - |
| FR-006 | planted open/closed checks in the driver | both | - |

```
PATH   library only (no CLI/MCP/window caller names a role yet; the caller that will is the studio repair slot)
INPUT  a finding, role "independent_critic" (does not propose) and role "no_such_role"
SEES   repair.not_permitted naming the role; song hash unchanged
STORED nothing
KILL   not applicable
NOT    role "music_theorist" gets the person's result
TEST   backlog.mg3493.ac01, backlog.mg3493.ac02 (library calls)
```
Visible text: the refusal message "role R does not propose changes, so it may not repair the song" is new text of a new code; it waits for owner.
Plant: planted-3493-any-role-repairs.patch. Red: backlog.mg3493.ac01 (21 misses) and ac02 (planted-closed-check reported unequal) in C:/GIT/MidiGenesis-tmp/slot8-g21/plants/red-A-ctest.log. Green after revert: C:/GIT/MidiGenesis-tmp/slot8-g21/plants/green-ctest.log (27 of 27, 12-25). Plants applied together in one build with the others of group 21 (disjoint files; C:/GIT/MidiGenesis-tmp/slot8-g21/plants/red-A.patch).
