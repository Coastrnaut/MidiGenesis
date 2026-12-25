# Tasks: The Claude keys window truth and key-free import output (MG-4535)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/keys-window-and-import.md, quickstart.md
**Tests**: required; each red test is seen failing on today's code first.

## Phase 1: Setup

- [ ] T001 Register `backlog.mg_4535.ac01` (claude_key_routes_check keysPanelSaysWhatGoverns, mg_studio_tests, offscreen) beside the `_mg4060` loop in tests/qt/CMakeLists.txt:1243 and `backlog.mg_4535.ac02` for keys_cli_check in its CMake file

## Phase 2: User Story 1 - The window tells the truth about what stops a send (P1)

- [ ] T002 [US1] Red test keysPanelSaysWhatGoverns in tests/gui/claude_key_routes_check.cpp: three ledger states (empty; two keys with a past stop; a future stop through the facts function): the summary contains the contract's sentences (contracts/keys-window-and-import.md), names "Provider studio > Cost and budget", says "stopped since" for a past date, and never "Paid dispatch stops at" for a past date; closing and reopening the window gives the same text and leaves the ledger and credential store byte for byte unchanged (user path KILL/STORED)
- [ ] T003 [P] [US1] Add `keyRingGovernanceFacts(ledger, stopText, now)` to include/midigenesis/ai/key_ring.h and src/ai/provider/key_ring.cpp (Qt-free), with a core test row in the existing key ring core test for past, future and empty
- [ ] T004 [US1] Render the facts in `KeysPanel::refresh` (src/gui/keys_panel.cpp:130-135) as translatable strings plus the studio-budget sentence; the ledger-unreadable text unchanged

## Phase 3: User Story 2 - keys import prints no part of a key (P1)

- [ ] T005 [US2] Red test: in tests/cli/studio/keys/keys_cli_check.cpp invert the masked check (:559) to "no `masked` field" and extend the 8-character window scan (:619) to 4-character windows over the outputs of every `studio keys` command, `--dry-run` included, the ledger and the log
- [ ] T006 [US2] Remove `maskedLast4` and `r["masked"]` from src/cli/studio/studio_keys.cpp (:308, :390); rows hold "`line` (int), `label` (string), `cap_usd` (number)"; drop `masked` from the import JSON schema there (near :505) and from any schema test that lists it

## Phase 4: Polish

- [ ] T007 [P] docs/cli/README.md:3889 (`studio keys import` row) and its command catalog entry: no key text is shown, "masked last 4 at most" removed (spec FR-008); new CI docs test `docs.mg_4535_keys_text`
- [ ] T007a The window's clock seam (plan Design 2): optional `now` in src/gui/keys_panel.h; `backlog.mg_4535.ac01` covers a time before and after the stop date
- [ ] T008 Run `backlog.mg_4535.*`, `backlog.mg_4060.*`, the keys CLI checks and the key ring core test; no change in caps or sends (FR-006)

## Dependencies

T001 first; T002 red before T003-T004; T005 red before T006. US1 and US2 are independent.

## Implementation strategy

MVP: both stories (small). Lands with part M on one gate.

## Phase 5: Convergence

- [ ] T009 CRITICAL: stop printing the last four key characters in studio keys import (src/cli/studio/studio_keys.cpp:308 maskedLast4, :390 r["masked"]) and drop masked from the import JSON schema (:533), per FR-004, FR-007, SC-001 (contradicts)
- [ ] T010 Add keyRingGovernanceFacts and render the governed lanes, the stop date wording and the studio budget sentence in the Claude keys window, per FR-001, FR-002, FR-003, SC-002 (missing)
- [ ] T011 Register backlog.mg_4535.ac01 (keysPanelSaysWhatGoverns, three ledger states, before and after the stop date) and backlog.mg_4535.ac02 (4-character windows over every keys output, ledger and log), per SC-001, SC-002 (missing)
- [ ] T012 Remove "masked last 4" from docs/cli/README.md and the command catalog and add docs.mg_4535_keys_text, per FR-008 (missing)

## Gate 4c review (2026-12-25)

- T001-T008 stay open: not implemented; converge (2026-12-25) appended T009-T012, including the key-text leak in studio keys import.
