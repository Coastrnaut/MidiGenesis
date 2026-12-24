# Converge (first look by the group-2 builder; the converge that counts is the lead's named reader, 5b)

Date 2026-12-24. Commit: the group-2 branch after 79590acdb1 (feat/group-2-song-folder). Outcome: first look, clean. The
behaviour was already on main (MG-878); this feature adds the AC's own test name and the explicit no-database check.

Entry point: `midigenesis_ws compose DIR [--seed N] [--rounds 0..3]` (src/cli_ws/ws_cli.cpp:2362 cmdCompose, :2444
openExistingForWrite) -> :831 openExistingForWrite: a missing folder (:835-836, ws.cli.not_found) and a folder without
workspace.sqlite (:837-838, ws.cli.not_workspace) are refused before openForWrite (:839) can create or lock anything; then
`midigenesis_ws create DIR --title T` (:1048 cmdCreate).

| Item | Code | Registered test (`ctest -N`, labels) |
|---|---|---|
| FR-001 refused before anything is written | ws_cli.cpp:835-839 | backlog.cap_0228.ac01_failed_compose_leaves_no_files (tier_gate); cli.r6_compose_empty_folder (tier_gate) |
| FR-002 folder unchanged; says nothing was created and create comes first | ws_cli.cpp:836, :838 (the words) | same two tests (listing compared, no workspace.sqlite, no workspace.lock) |
| FR-003 create works afterwards | ws_cli.cpp:1048 | same two tests |
| FR-004 the AC's own test name with the no-database check | tests/cli/CMakeLists.txt:1084-1093 | backlog.cap_0228.ac01_failed_compose_leaves_no_files ("OK refusals=6") |
| SC-001 3 of 3 folder kinds refused and unchanged | | same |
| SC-002 2 of 2 creates succeed | | same |
| Plants | spec-handover/planted-1630-open-first.patch, planted-1630-silent.patch, planted-1630-lock-file-g2.patch (the 12-23 lock-file patch did not compile: no <fstream>) | red logs in spec-handover/MG-1630-plants-run-2026-12-24/ |

Acceptance (research template):

```
PATH   command: midigenesis_ws compose SONG --seed 7 --rounds 0, then midigenesis_ws create SONG --title T
INPUT  a missing folder, an empty folder, a folder holding one unrelated file
SEES   exit 3 and "... holds no song workspace; nothing was created (run create first for a new workspace)"; create exit 0
STORED nothing after the refusal (listing equal, no workspace.sqlite, no workspace.lock); the song after create
KILL   n/a (the refusal stores nothing; nothing is paid)
NOT    the planted openForWrite first: a workspace.sqlite or lock file appears and the tests go red
TEST   backlog.cap_0228.ac01_failed_compose_leaves_no_files (gate tier), runs the midigenesis_ws binary; also the group's
       end-to-end cli.group2_song_folder_e2e step 1
```
