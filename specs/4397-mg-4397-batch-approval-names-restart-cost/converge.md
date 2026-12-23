# Converge: MG-4397 (the approval of a batch names what a restart costs)

Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/mg4374/. Reading the code gave two corrections before this table: the label in the tab **Song factory** did not wrap, and the spec said that an
approval always counts after an update; an older rule (MG-3675) asks again for every new program. Nothing is open; no task was appended.

CLI = src/cli/factory_batch_cli.cpp; CLI test = tests/cli/factory_ask.cmake, part 6.

| Item | Met by | Test |
|---|---|---|
| FR-001 | one constant: include/midigenesis/ai/factory.h:99 | CLI test, tests/gui/test_factory_ask.cpp, tests/gui/test_factory_panel.cpp, each with its own copy of the text |
| FR-002, US1/AC1, AC2 | src/gui/factory_ask_view.cpp:163; src/gui/factory_run_page.cpp:342 | test_factory_ask planPilotRelease; test_factory_panel approvalNamesRestartAndCoversReruns |
| FR-003, US1/AC3 | CLI:137 ask, :533 plan and run --dry-run, :239 interleave --dry-run, :321 consent | CLI test says_again |
| US1/AC4 | CLI:261 help | CLI test says_again(help) |
| FR-004 | CLI:137, src/gui/factory_ask_view.cpp:162 | CLI test and test_factory_ask: "nothing is resent" is gone |
| FR-005, SC-002, US2/AC1 | src/ai/factory/factory_run.cpp:754-757 (unchanged) | CLI test: six songs, a second start sends 1 |
| US2/AC2 | src/ai/factory/factory_run.cpp:748-752 (unchanged) | CLI test: a finished and an uncertain song rerun, same request, same approval; test_factory_panel on a route that checks the approval |
| US2/AC3 | src/ai/factory/factory_run.cpp:866 (unchanged) | test_factory_panel: refused with consent.required; CLI test: all six songs are sent |
| FR-006, SC-003, US3/AC1, AC2 | the text enters no plan, request or approval; consentStale is unchanged | CLI test: fingerprint of a program from before; the text is in no file of the run folder |
| FR-007 | no change in src/ai/factory | core.factory_run, cli.factory_* |
| FR-008 | the lines are added, none is changed | CLI test; cli.factory_* |
| FR-009 | docs/cli/README.md, docs/guides/ai-composer.md, docs/guides/privacy-security.md | read; docs.* |
| FR-010 | mock route | all of the above |
| SC-001 | 8 places | the rows FR-002, FR-003 and US1/AC4 |
