# Tasks: The Claude keys window truth and key-free import output (MG-4535)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/keys-window-and-import.md, quickstart.md
**Tests**: required; each red test is seen failing on today's code first.

## Phase 1: Setup

- [X] T001 (log: MidiGenesis-tmp/t1-build-logs/t1.log, passed) Register `backlog.mg_4535.ac01` (claude_key_routes_check keysPanelSaysWhatGoverns, mg_studio_tests, offscreen) beside the `_mg4060` loop in tests/qt/CMakeLists.txt:1243 and `backlog.mg_4535.ac02` for keys_cli_check in its CMake file

## Phase 2: User Story 1 - The window tells the truth about what stops a send (P1)

- [X] T002 [US1] (logs: t1.log; red with planted-4535-old-text, spec-handover/4535-plants-run-2026-12-24/round-A.txt) Red test keysPanelSaysWhatGoverns in tests/gui/claude_key_routes_check.cpp: three ledger states (empty; two keys with a past stop; a future stop through the facts function): the summary contains the contract's sentences (contracts/keys-window-and-import.md), names "Provider studio > Cost and budget", says "stopped since" for a past date, and never "Paid dispatch stops at" for a past date; closing and reopening the window gives the same text and leaves the ledger and credential store byte for byte unchanged (user path KILL/STORED)
- [X] T003 [P] [US1] (log: t1.log core.r6_multikey_hard_stop passed; placed in include/midigenesis/ai/key_ring.h and src/ai/keys/key_ring.cpp) Add `keyRingGovernanceFacts(ledger, stopText, now)` to include/midigenesis/ai/key_ring.h and src/ai/provider/key_ring.cpp (Qt-free), with a core test row in the existing key ring core test for past, future and empty
- [X] T004 [US1] (log: t1.log) Render the facts in `KeysPanel::refresh` (src/gui/keys_panel.cpp:130-135) as translatable strings plus the studio-budget sentence; the ledger-unreadable text unchanged

## Phase 3: User Story 2 - keys import prints no part of a key (P1)

- [X] T005 [US2] (logs: t1.log; red with planted-4535-last4, round-B.txt) Red test: in tests/cli/studio/keys/keys_cli_check.cpp invert the masked check (:559) to "no `masked` field" and extend the 8-character window scan (:619) to 4-character windows over the outputs of every `studio keys` command, `--dry-run` included, the ledger and the log
- [X] T006 [US2] (log: t1.log) Remove `maskedLast4` and `r["masked"]` from src/cli/studio/studio_keys.cpp (:308, :390); rows hold "`line` (int), `label` (string), `cap_usd` (number)"; drop `masked` from the import JSON schema there (near :505) and from any schema test that lists it

## Phase 4: Polish

- [X] T007 [P] (log: t1-build-logs/final-targeted.log docs.mg_4535_keys_text passed; the catalog entry renewed in 802c779158) docs/cli/README.md:3889 (`studio keys import` row) and its command catalog entry: no key text is shown, "masked last 4 at most" removed (spec FR-008); new CI docs test `docs.mg_4535_keys_text`
- [X] T007a (log: t1.log) The window's clock seam (plan Design 2): optional `now` in src/gui/keys_panel.h; `backlog.mg_4535.ac01` covers a time before and after the stop date
- [X] T008 (log: t1-build-logs/final-targeted.log backlog.mg_4535.ac01/ac02, all 12 backlog.mg_4060.*, cli.r6_studio_keys, cli.r6_studio_keys_import, cli.r6_studio_keys_redaction and the 6 core.r6_multikey_* passed) Run `backlog.mg_4535.*`, `backlog.mg_4060.*`, the keys CLI checks and the key ring core test; no change in caps or sends (FR-006)

## Dependencies

T001 first; T002 red before T003-T004; T005 red before T006. US1 and US2 are independent.

## Implementation strategy

MVP: both stories (small). Lands with part M on one gate.

## Phase 5: Convergence

- [X] T009 CRITICAL: stop printing the last four key characters in studio keys import (src/cli/studio/studio_keys.cpp:308 maskedLast4, :390 r["masked"]) and drop masked from the import JSON schema (:533), per FR-004, FR-007, SC-001 (contradicts) (in the tree at 755f93ebdc: src/cli/studio/studio_keys.cpp:355-386 and :528-529, no maskedLast4; backlog.mg_4535.ac02 Passed in gate 5, run 20261225T090138Z)
- [X] T010 Add keyRingGovernanceFacts and render the governed lanes, the stop date wording and the studio budget sentence in the Claude keys window, per FR-001, FR-002, FR-003, SC-002 (missing) (in the tree at 755f93ebdc: src/gui/keys_panel.cpp:133-146, src/ai/keys/key_ring.cpp:404; backlog.mg_4535.ac01 and core.r6_multikey_hard_stop Passed in gate 5)
- [X] T011 Register backlog.mg_4535.ac01 (keysPanelSaysWhatGoverns, three ledger states, before and after the stop date) and backlog.mg_4535.ac02 (4-character windows over every keys output, ledger and log), per SC-001, SC-002 (missing) (both registered and Passed in gate 5, run 20261225T090138Z)
- [X] T012 Remove "masked last 4" from docs/cli/README.md and the command catalog and add docs.mg_4535_keys_text, per FR-008 (missing) (docs.mg_4535_keys_text Passed in windows-ci run 51773044665 at c7c7887b3e)

## Phase 6: Outside converge (2026-12-25, outside reader, research; 76397bbd15): GAPS

- [x] T014 (gate 30, run 20261230T205951Z at 1071ab1513, C:/GIT/MidiGenesis-tmp/evidence-backup-g30/test-product.log, sha256 cd67b8a57e: backlog.mg_4535.ac01 no. 2441 Passed; src/gui/keys_panel.cpp:130-132) [US1] keys_panel.cpp refresh(): with an unreadable ledger, still add the studio-sends sentence (account key, Provider studio > Cost and budget); add the unreadable state to keysPanelSaysWhatGoverns (FR-001)

## Gate 4c review (2026-12-25)

- This review read gate 4c's revision, before the build of 755f93ebdc joined: T001-T008 were not implemented there. They are since gate 5 (run 20261225T090138Z), and T009-T012 with them.
