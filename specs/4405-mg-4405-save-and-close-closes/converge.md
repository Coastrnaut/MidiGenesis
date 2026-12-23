# Converge: MG-4405 ("Save & close" in Run controls really closes)

Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/.

| Item | Code | Test | Result |
|---|---|---|---|
| FR-001 the window's own close | src/gui/studio_shell.cpp:1399 | tests/gui/test_save_and_close_closes.cpp:208 closesTheStudio | pass (own-3.log, plants-table.txt, plants-table-2.txt) |
| FR-002 only the window records a normal close | src/orchestration/session_controls.cpp:306 | tests/gui/test_save_and_close_closes.cpp:251 staysOpen; tests/core_standalone/session_controls_check.cpp:162 | pass (own-3.log, plants-table.txt, plants-table-2.txt) |
| FR-003 pause and what is open | src/orchestration/session_controls.cpp:284 | tests/core_standalone/session_controls_check.cpp:149 closeAndReopen; tests/gui/test_session_controls_bar.cpp | pass (own-3.log, plants-table.txt, plants-table-2.txt) |
| FR-004 typed text stays | src/orchestration/session_controls.cpp:304 | tests/gui/test_save_and_close_closes.cpp:251 staysOpen; tests/core_standalone/session_controls_check.cpp:162 | pass (own-3.log, plants-table.txt, plants-table-2.txt) |
| FR-005 it says that it stayed open | src/gui/session_controls_bar.cpp:202 | tests/gui/test_save_and_close_closes.cpp:251 staysOpen | pass (own-3.log, plants-table.txt, plants-table-2.txt) |
| FR-006 a failure keeps the window and its reason | src/gui/session_controls_bar.cpp:187 | tests/gui/test_save_and_close_closes.cpp:290 notSaved | pass (own-3.log, plants-table.txt, plants-table-2.txt) |
| FR-007 nothing is sent | the button has no connection to a model | tests/gui/test_session_controls_bar.cpp (request count unchanged) | pass (own-3.log, plants-table.txt, plants-table-2.txt) |
| FR-008 the guide | docs/guides/ai-composer.md:192 | by reading | read; the docs tests have not run on this branch |
| SC-001 1 press closes | as FR-001 | tests/gui/test_save_and_close_closes.cpp:208 closesTheStudio | pass (own-3.log, plants-table.txt, plants-table-2.txt) |
| SC-002 0 false records | as FR-002 | tests/gui/test_save_and_close_closes.cpp:251 staysOpen | pass (own-3.log, plants-table.txt, plants-table-2.txt) |
| SC-003 the text comes back | as FR-004 | tests/gui/test_save_and_close_closes.cpp:251 staysOpen | pass (own-3.log, plants-table.txt, plants-table-2.txt) |
| SC-004 every plant fails its case | C:/GIT/MidiGenesis-tmp/spec-handover/planted-4405-*.patch | quickstart.md | pass (own-3.log, plants-table.txt, plants-table-2.txt) |
