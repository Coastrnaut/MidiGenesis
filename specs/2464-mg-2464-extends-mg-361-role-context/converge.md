# Converge MG-2464
Date: 2026-12-24 · Branch: feat/group-21-roles (slot-8) · Outcome: part (workspace binding built; session binding and the studio output not wired)
Brief: lineage = proposal id (the candidate revision; for chart.patch the kept candidate's hash). Ruling R168: the role cap is 16.

| ID | Entry-point caller | Test | Gap |
|----|----|----|----|
| FR-001/002, SC-001 | `midigenesis_ws studio role run` -> `mcp/studio/studio_roles.cpp:320` buildRoleClientTools -> propose handler `mcp/tools/role_tools.cpp:695` `proposalLineage` | backlog.r8_191.ac01 | the studio role output does not yet print the lineage (its output schema is a recorded catalog; left for the lead) |
| FR-003/004, SC-002 | `role_tools.cpp` `missingOperations` (log events not executed with note "unknown tool") | backlog.r8_191.ac01 | no product caller fills `RoleToolRun::missing` yet |
| FR-004a | session binding (`RoleToolSession::Staged::editedTracks`, T007) | - | not built |
| FR-005 | the role's offered set unchanged (checked) | backlog.r8_191.ac01 | - |
| FR-006/007/008, SC-003 | propose handler `role_tools.cpp:681` refuses another song's version with `mcp.roletools.song_mismatch` before registry.call | backlog.r8_191.ac02 | - |
| FR-009, SC-005 | `lineageFromJson` / `missingOperationsFromJson` read old records as not recorded / [] | backlog.r8_191.ac01 | - |
| FR-010 | scripted inputs only | both | - |
| FR-011 | lineage carries track ids and names only | by construction | no statistics_only run in the test |
| SC-004 | F1 lineage removed, F2 names dropped, F3 binding ignored | both | - |

```
PATH   command: midigenesis_ws studio role run (mock provider) -> the role's song_propose tool
INPUT  song A and song B; a propose on A naming B's revision token
SEES   tool error "mcp.roletools.song_mismatch: the base revision does not belong to the song this run is bound to; nothing was staged"
STORED nothing in A or B (heads, tokens, branches unchanged)
KILL   not applicable (refused before anything is staged)
NOT    a propose on A with A's token stages one candidate whose lineage names exactly the edited tracks
TEST   backlog.r8_191.ac02 (calls the role tools built by buildRoleClientTools, not the CLI)
```
Text sent to an AI: the song_mismatch tool error is new text a model receives; it waits for owner.
Plant: planted-2464-no-song-binding.patch. Red: backlog.r8_191.ac02 ('another song's version is refused' and 'F3: the refusal is the binding's own') in C:/GIT/MidiGenesis-tmp/slot8-g21/plants/red-A-ctest.log; ac01 stays green as expected (the plant only skips the song binding). Green after revert: C:/GIT/MidiGenesis-tmp/slot8-g21/plants/green-ctest.log (27 of 27, 12-25). Plants applied together in one build with the others of group 21 (disjoint files; C:/GIT/MidiGenesis-tmp/slot8-g21/plants/red-A.patch).
