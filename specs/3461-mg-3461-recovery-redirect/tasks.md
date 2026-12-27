# Tasks: Recovery text for a refused redirect (MG-3461)

**Input**: spec.md, plan.md, research.md, quickstart.md in this folder

## Phase 1: Setup

- [X] T001 Confirm the 18 network refusal codes (quoted `net.<name>` in src/qt, without `net.ok_*`) listed in research.md R1

## Phase 2: User Story 1 - A refused redirect explains itself (P1)

**Goal**: `net.redirect` has its own cause and action. **Independent test**: `core.shell_recovery`.

- [X] T002 [US1] Add Entry rows for the 18 network codes (None focus) to kEntries in src/shell/recovery.cpp
- [X] T003 [US1] Add fixed cause/action sentences for each network code in recoveryMessage() in src/shell/recovery.cpp (net.redirect: "The model address tried to send the request to another address, and the request did not follow it." / "Check the endpoint address in the AI settings, then try again.")
- [X] T004 [US1] Update tests/core_standalone/shell_recovery_check.cpp: count 46, a network group of 18, the exact net.redirect sentences, and that no network text changes with facts given

## Phase 3: User Story 2 - No network refusal falls back to the general text (P2)

**Goal**: a check fails for a network code without an entry. **Independent test**: `core.net_recovery_codes*`.

- [X] T005 [P] [US2] Write tests/core_standalone/net_recovery_codes.cmake: collect `"net.<name>"` literals from src/qt (plus optional EXTRA file), drop `net.ok_*`, compare with `Entry{"net.` rows of src/shell/recovery.cpp, print `net-recovery-codes: OK codes=N` or fail naming each missing code
- [X] T006 [P] [US2] Add the planted source tests/core_standalone/fixtures/net_planted.cpp.txt raising `net.planted`
- [X] T007 [US2] Register core.net_recovery_codes and core.net_recovery_codes_planted (the planted run passes on PASS_REGULAR_EXPRESSION "missing recovery entry: net.planted") in tests/shell.cmake

## Phase 4: Polish

- [X] T008 Build Release and run `ctest -R "^core\.(shell_recovery|net_recovery_codes)"` per quickstart.md

## Dependencies

T001 -> T002 -> T003 -> T004; T005, T006 parallel to US1; T007 after T005/T006; T008 last. MVP: US1.

Converge 2026-12-18: all tasks done; targeted tests passed in the slot (build/t3.log: 461 of 461, including this feature's tests).

## Phase 5: Convergence

- [X] T009 (done 2026-12-24: Models > Provider studio > Check connection (ProviderStudio::runProvider, src/gui/provider_studio.cpp) shows the catalogue's cause and action with the code for every net.* code the catalogue knows, the transport's text only in the log; window test test_redirect_recovery_text (loopback stand-in answering 307: the catalogue's sentences, no address, 1 connection) red before the fix (group-logs/g3/test-3461-red.log) and green after with test_provider_studio, test_mg4379_lost_settings_window, test_served_model_text, core.shell_recovery and core.net_recovery_codes (group-logs/g3/test-3461.log); planted-3461-raw-text turns it red, spec-handover/3461-plants-run-2026-12-24/test-plant.log; docs/guides/privacy-security.md item 7) Reach the net.* recovery text from a product entry point: no studio window action, CLI command or MCP tool turns a network refusal into the catalogue's text (the callers of recoveryMessage are the export failure, the export assistant, the quick start wizard and the Compose page, none of which receives a net.* code; the AI routes show the transport's own message), so a refused redirect never reaches the person as the new sentences; route the studio's AI failure line through the catalogue for net.* codes, or name the id that does, per FR-001, US1/AC1 (partial) (group 3 first look, 2026-12-24)
