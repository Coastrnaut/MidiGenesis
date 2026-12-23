# Converge: MG-4177

By reading, 2026-12-23, after the reader's finding. Nothing of the change since 33f9fddf3d has been compiled or run (T014,
T016 to T020 open). check = tests/core_standalone/mg4177_import_roles_check.cpp, window =
tests/gui/test_mg4177_import_roles.cpp.

| Item | Code | Test |
|---|---|---|
| AC-1, FR-001, FR-003, SC-001 | smf.cpp:684-704 name rule, :988-1003 role of a part | check judgeNamed 13 of 13, name-rule cases; window ownSongKeepsItsRoles; planted program-only reading |
| AC-1, command line and MCP | not done on purpose: they keep `program_v1` (Clarifications 2026-12-23) | ledger note proposed |
| AC-2, FR-002, FR-009, SC-002, SC-004 | defaults in smf.h, song_open.h; mainwindow.cpp importMidiFileCommand is the only NamesV2 | check judgeDefault, foreign names; window foreignFileReadsAsBefore; planted names_v2 default |
| AC-2, FR-006 (for MG-3974) | smf.cpp:998 | check, order of the list |
| AC-3, FR-005, SC-003 | smf.cpp:996 | check, "lead" and "percussion" on channel 10 |
| AC-4, FR-010 | contracts/role-reading.md | check judgeDefault |
| FR-004 | smf.cpp:988 | check, song mark case |
| FR-007, SC-005 | mainwindow.cpp:2267-2273 | window, exact sentence; none for a foreign file |
| FR-008 | song_open.cpp:105, :107 | check, both bass-by-register cases |
| FR-011, FR-012 | no change to export, empty lanes, instruments, MGL; nothing stored | check, songText compare |
| FR-013 | mainwindow.cpp importMidiFile: preview and import use the same opened song | by reading only |
| FR-014, US4/AC1 | smf.cpp:1001; mainwindow.cpp:2274-2280 | check judgeStorable and lists; window, exact sentence |
| FR-015, SC-006, US4/AC2, US4/AC3 | smf.cpp:996 (a drum role on channel 10 only); validate.cpp unchanged | check judgeStorable; window drumNamesAreStoredAndReopened (off, on, both), storeRefusesADrumRoleOffChannel10; planted-4177-drum-role-any-channel.patch |
