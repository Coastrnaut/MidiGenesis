# Converge MG-3351
Date: 2026-12-24 · Branch: feat/group-21-roles (slot-8) · Outcome: tests only, green; no product change (FR-005)
Ruling (lead, R168): the MG-3938 rule stands: the person may mute, solo or group a locked track in the studio; these tests use a
Strict workspace request and never claim the studio refuses.

| ID | Entry-point caller | Test | Gap |
|----|----|----|----|
| FR-001/002, SC-001 | workspace commit `ws::WorkspaceService::commit` (Strict manual edit) -> lock rule `workspace/lock_rule.cpp:125` | core.protected_track_mix | - |
| FR-003, SC-002 | MCP `arrangement.apply` -> `mcp.workspace.transaction_refused` + `mgl.tx.locked_track` | mcp.protected_track_mix | - |
| FR-004 | mixed proposal, unlock-and-mute, agent caller: same tests | core.protected_track_mix | the "agent's own step" case: an Allowed own step mutes the locked Lead but program stays refused (as the code does today; recorded, not changed) |
| FR-005 | no product code | - | - |

```
PATH   MCP tool: arrangement.apply {mute|program on the locked LEAD}
INPUT  a song with a locked LEAD and an unlocked BASS
SEES   mcp.workspace.transaction_refused naming mgl.tx.locked_track; on BASS the change is applied
STORED nothing for the refused calls (head and history unchanged)
KILL   not applicable (nothing paid)
NOT    the same call on BASS succeeds (control)
TEST   mcp.protected_track_mix (calls the MCP tool itself); core.protected_track_mix (workspace commit)
```
Plants: test-only. planted-3351-expectation-on-unlocked.patch (every change aimed at the unlocked Bass) is red: core.protected_track_mix '5 refusals on the locked track (0)' in C:/GIT/MidiGenesis-tmp/slot8-g21/plants/red-A-ctest.log. The four MG_PLANT modes (T005: mute_on_unlocked, program_on_unlocked, volume_on_unlocked, nothing_stored_skipped) each exit 1 (C:/GIT/MidiGenesis-tmp/slot8-g21/plants/green-3351-*.log). Green after revert: C:/GIT/MidiGenesis-tmp/slot8-g21/plants/green-ctest.log (27 of 27, 12-25). The 7-test regex lists 7 (C:/GIT/MidiGenesis-tmp/slot8-g21/plants/green-3351-list.log) and all pass there.
