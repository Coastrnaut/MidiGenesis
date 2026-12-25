# Converge MG-3060
Date: 2026-12-24 · Branch: feat/group-21-roles (slot-8) · Outcome: built, tests green
Ruling (lead, R168): a change only to sourceTrack is refused with nothing to name.

| ID | Entry-point caller | Test | Gap |
|----|----|----|----|
| FR-001/002, SC-001 | any workspace commit -> `workspace/lock_rule.cpp:125` -> `orch::lockViolations` -> `orchestration/lock_check.cpp:322` (settings named with old and new value) | backlog.mg_3060.ac01_locked_track_channel_flagged | - |
| FR-003, SC-002 | `lock_check.cpp` enteringChanges names "channel" for a track sounding in locked bars | backlog.mg_3060.ac01_channel_entering_locked_bars_flagged | - |
| FR-004 | merge question `lock_check.cpp:544` uses the same enteringChanges | covered by the same function; no separate merge test | merge path not driven by its own test |
| FR-005, SC-003 | planted oracle cases | backlog.mg_3060.ac01_planted_channel_blind_check_rejected | - |
| FR-006 | text unchanged when no setting is named | existing cli.locks_before_saving_*, core.locked_bars_workspace (targeted run) | - |

```
PATH   command: midigenesis_ws edit/import onto a song with a locked track (the workspace commit refuses through lock_rule.cpp:125)
INPUT  a locked Bass whose only change is channel 2 -> 5
SEES   ws.service.locked: "track Bass is locked (its settings would change: channel 2 to 5)"
STORED nothing (refused)
KILL   not applicable
NOT    the same change on an unlocked track that is silent in locked bars is accepted
TEST   backlog.mg_3060.ac01_* (library calls of the lock check the commit uses)
```
Visible text: the added ": channel 2 to 5" detail is new refusal text; built behind the existing words, waits for owner.
Plant: planted-3060-channel-blind.patch. No red log yet: the planted build waited out the 30-minute token bound on 12-25 (slot8-g21/bp.log); the plant tasks stay open.
