# Converge: MG-4104 (2026-12-22, batch P, by reading)

Outcome: the code meets all 9 FR and 5 SC. Two test gaps were reported to the lead, not ticked (rows FR-003 and FR-004). Checked
against src/qt/cli_studio_route.cpp, src/gui/ai_connection_wiring.cpp, src/gui/ai_connection.cpp, src/gui/factory_ask_view.cpp,
src/gui/studio_shell.cpp, src/gui/panels.cpp and tests/gui/test_offline_stops_claude_code.cpp (cited as test:line).

| Item | Met by (code) | Test | Gap |
|------|---------------|------|-----|
| FR-001 | cli_studio_route.cpp:331 `offlineRefusal` first in `prepare`; the verb transport goes through `prepare` | test:112-134 prepare and the verb transport refuse `net.offline`, no preview opens | none |
| FR-002 | cli_studio_route.cpp:448-452 in `send` before any start | test:135-139 Send of the earlier preview: `net.offline`, `!started` | none |
| FR-003 | factory_ask_view.cpp:366 (arm), :377 (resolve); studio_shell.cpp:1086, :1091 (the shell's resolver) | test:140-146 the arm only | gap (test): neither resolver is exercised under Offline; met by reading only |
| FR-004 | ai_connection.cpp:871-876 `providerChanged` calls `cancel()` while `offlineChosen()` | test:151-177 ended within 10 s, `run_end` cancelled, 1 program start | gap (test): "what arrived is kept" is not asserted (no check of the saved stream or partial reply after the cancel) |
| FR-005 | cli_studio_route.cpp:321-327 the message names Models > Network mode, Local only or Approved remote | test:93-103 `refusesOffline` checks the code and "Models > Network mode" | none |
| FR-006 | ai_connection_wiring.cpp:165-168 `contains("network/mode")` first | test:179-185 prepare succeeds with nothing stored | none |
| FR-007 | one function `offlineRefusal` (cli_studio_route.h:204-206) called at prepare, send, arm and both resolvers; no change in the usage reader | by reading | none |
| FR-008 | stand-in program only (tests/qt/CMakeLists.txt stand-in definitions) | test:194-206 planted fault in the test; product plants in plan.md Results | none |
| FR-009 | panels.cpp:559 `QComboBox::activated` calls `setNetworkMode` | test:186-192 picking the shown Offline entry stores it and Claude Code refuses | none |
| SC-001 | as FR-001..003 | test:146 `programStarts() == 0`, 4 entry points | none |
| SC-002 | as FR-004 | test:166-177 | none |
| SC-003 | as FR-006 | test:183-184 | none |
| SC-004 | as FR-008 | test:203 and `MG_PLANT_4104_MODE_NOT_READ` (4 cases fail) | none |
| SC-005 | as FR-009 | test:189-192 and `MG_PLANT_4104_SHOWN_OFFLINE_NOT_STORED` (fails it) | none |
| US1 AC1-4 | as FR-001..003, FR-005 | test:112-149 | as FR-003 |
| US2 AC1 | as FR-004 | test:151-177 | as FR-004 |
| US3 AC1 | as FR-006 | test:179-185 | none |
