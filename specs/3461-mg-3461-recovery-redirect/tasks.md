# Tasks: Recovery text for a refused redirect (MG-3461)

**Input**: spec.md, plan.md, research.md, quickstart.md in this folder

## Phase 1: Setup

- [ ] T001 Confirm the 18 network refusal codes (quoted `net.<name>` in src/qt, without `net.ok_*`) listed in research.md R1

## Phase 2: User Story 1 - A refused redirect explains itself (P1)

**Goal**: `net.redirect` has its own cause and action. **Independent test**: `core.shell_recovery`.

- [ ] T002 [US1] Add Entry rows for the 18 network codes (BriefField focus) to kEntries in src/shell/recovery.cpp
- [ ] T003 [US1] Add fixed cause/action sentences for each network code in recoveryMessage() in src/shell/recovery.cpp (net.redirect: "The model address tried to send the request to another address, and the request did not follow it." / "Check the endpoint address in the AI settings, then try again.")
- [ ] T004 [US1] Update tests/core_standalone/shell_recovery_check.cpp: count 46, a network group of 18, the exact net.redirect sentences, and that no network text changes with facts given

## Phase 3: User Story 2 - No network refusal falls back to the general text (P2)

**Goal**: a check fails for a network code without an entry. **Independent test**: `core.net_recovery_codes*`.

- [ ] T005 [P] [US2] Write tests/shell/net_recovery_codes.cmake: collect `"net.<name>"` literals from src/qt (plus optional EXTRA file), drop `net.ok_*`, compare with `Entry{"net.` rows of src/shell/recovery.cpp, print `net-recovery-codes: OK codes=N` or fail naming each missing code
- [ ] T006 [P] [US2] Add the planted source tests/shell/fixtures/net_planted.cpp.txt raising `net.planted`
- [ ] T007 [US2] Register core.net_recovery_codes and core.net_recovery_codes_planted (WILL_FAIL-free: FAIL_REGULAR_EXPRESSION inverted via PASS_REGULAR_EXPRESSION "missing recovery entry: net.planted") in tests/shell.cmake

## Phase 4: Polish

- [ ] T008 Build Release and run `ctest -R "^core\.(shell_recovery|net_recovery_codes)"` per quickstart.md

## Dependencies

T001 -> T002 -> T003 -> T004; T005, T006 parallel to US1; T007 after T005/T006; T008 last. MVP: US1.
