# Tasks: Consent entry-point register and preselection guard (MG-1320)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/consent-entry-points.md

**Test regex (targeted run)**: `^(backlog\.cap_0034\.ac0[1-3]_[a-z_]+|core\.online_offer_consent_declined|governance\.(interface_index|r6_test_honesty))$`

Operator part (never an agent): the independent human review of each entry point and setting its `review.state` to
`reviewed`. Every task below leaves all reviews `pending`.

## Phase 1: Setup

- T001 ~~Write RESUME.md (stage, open tasks) in specs/1320-mg-1320-privacy-provider-consent-store-and-dialog-operator-guard/RESUME.md~~ Struck 2026-12-28: a working step; RESUME.md was never committed and the folder holds none (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861).

## Phase 2: Foundational

- T002 ~~Re-run the consent marker search of research R2 over src/ (`ConsentDialog dlg(`, `ConnectClaudeDialog` construction, `grant(` on a line naming `consent` or `ConsentScope`, `recordProvider(`, `recordSongConsent(`, `writeConsent(`, `recordConsent(`) and note every hit file in RESUME.md; expected entry files: src/gui/mainwindow.cpp, src/gui/provider_studio.cpp, src/gui/composer_session.cpp, src/gui/ai_connection.cpp, src/gui/studio_shell.cpp, src/gui/connect_claude_dialog.cpp, src/ai/provider/claude_connect.cpp, src/gui/cli_send_preview.cpp, src/cli/studio/studio_provider.cpp, src/cli/factory_batch_cli.cpp; definitions: src/gui/consentdialog.cpp, src/qt/consent.cpp, src/workspace/consent_store.cpp, src/ai/factory/factory_run.cpp, src/qt/claude_connect_service.cpp, src/qt/cli_studio_route.cpp~~ Struck 2026-12-28: a working step around RESUME.md, which was never committed; the search is now done by the register check, backlog.cap_0034.ac01_enumerate_consent_flows, green in gate 14, MG-1807 run 20261228T230637Z (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861).
- [x] T003 Create the register tests/resources/privacy/consent-entry-points.json: `schema` "mg.consent.entry_points/1", `note` (only a person sets a review to reviewed), `definitions`, and 9 entries per contracts/consent-entry-points.md (gui.connect_claude sources: src/gui/connect_claude_dialog.cpp, src/gui/ai_connection.cpp, src/ai/provider/claude_connect.cpp; gui.claude_code_consent sources: src/gui/cli_send_preview.cpp, "initial_focus" the deny control, keyboard_order allow>deny as the platform lays it out); every field of data-model.md ("default_action": "decline"; enter/escape/close/no_input "decline" for window entries; "prominence" values primary|equal|secondary; "text_constant" consent_text|local_consent_text|none; "author_role" engineering; "review": {"state": "pending"}); wording copied from src/gui/consentdialog.cpp:20-21, src/gui/connect_claude_dialog.cpp:21-27 and the Claude Code box title and wording of src/gui/cli_send_preview.cpp:176; CLI entries with "explicit_flag" "--i-agree" and "--plan-sha256"; no names, e-mail, credentials, prompts or personal paths

## Phase 3: User Story 1 - one register lists every entry point with its flows (P1)

**Independent test**: `backlog.cap_0034.ac01_enumerate_consent_flows`

- [x] T004 [US1] In tests/core_standalone/consent_entry_points_check.cpp: load the register with mg::Json (closed objects, unknown field or wrong schema → `consent.entry.register`), validate every entry field of data-model.md (1..64 entries, unique ids `gui.*|cli.*|factory.*`, keyboard_flow non-empty and naming Enter, Escape and Tab for window entries, pointer_flow naming close for window entries, wording 1..2000 chars without control characters)
- [x] T005 [US1] Same file: scan `<root>/src` recursively (*.cpp, *.h) for the markers of research R2, skipping `definitions`; hit file not in any entry's `sources` → `consent.entry.unregistered <file>`; entry source without a marker → `consent.entry.stale <id>`; paths printed repo-relative with '/'
- [x] T006 [US1] Same file: mode `ac01` (validate + scan + listing; OK only with zero findings) and mode `list` (listing only, exit 0); listing lines `<id> route=<route> default=<default_action> focus=<initial_focus> order=<a>b> review=<state>` then `pending: <n> of <total>`; exit 2 on usage error or unreadable root

## Phase 4: User Story 2 - no entry point preselects consent (P1)

**Independent test**: `backlog.cap_0034.ac02_plant_preselected_consent`

- [x] T007 [US2] Same file: rules `consent.entry.preselected` (default_action or enter/escape/close/no_input not decline; command-line entry with empty explicit_flag), `consent.entry.order` (initial_focus is the allow control), `consent.entry.prominence` (allow ranked above decline, primary > equal > secondary), `consent.entry.wording` (missing wording or text_version, or text_version different from mg::ws::kConsentTextVersion / mg::ws::kLocalConsentTextVersion for the named text_constant)
- [x] T008 [US2] Same file: mode `ac02` builds planted copies in memory, each with one change, and requires exactly its expected finding and no other: `gui.consent_dialog.main_window` default_action "allow" → `consent.entry.preselected gui.consent_dialog.main_window`; initial_focus set to the allow control in `gui.claude_code_consent` → order; allow primary over decline secondary → prominence; `cli.studio_consent_record` explicit_flag "" → preselected; text_version 3 → wording; an extra entry for src/cli_ws/mcp_main.cpp → stale; a removed entry → unregistered; schema "mg.consent.entry_points/2" → register

## Phase 5: User Story 3 - human review recorded by a person only (P2)

**Independent test**: `backlog.cap_0034.ac03_independent_review_recorded`

- [x] T009 [US3] Same file: review rules: state pending|reviewed; reviewed needs reviewer_role (engineering|research|music|pm|owner), date YYYY-MM-DD and outcome accepted|changes_needed (`consent.entry.review`), reviewer_role != author_role (`consent.entry.review_not_independent`)
- [x] T010 [US3] Same file: mode `ac03` on planted entries: all pending passes; reviewed without date → review; reviewed by the author role → review_not_independent; a complete independent review passes; every reviewed entry of the committed register is complete (agents commit only pending; a person's later review must keep passing)

## Phase 6: Polish

- [x] T011 Register in tests/privacy_provider.cmake: `mg_test_program(mg_core_tests consent_entry_points_check core_standalone/consent_entry_points_check.cpp)` linked to mg_core, and `backlog.cap_0034.ac01_enumerate_consent_flows`, `backlog.cap_0034.ac02_plant_preselected_consent`, `backlog.cap_0034.ac03_independent_review_recorded` with `COMMAND mg_core_tests consent_entry_points_check <mode> "${PROJECT_SOURCE_DIR}"`, PASS_REGULAR_EXPRESSION "consent_entry_points_check: OK", TIMEOUT 300; add rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the core filter drops them
- [x] T012 (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861; governance.r6_test_honesty, governance.interface_index and governance.interface_index_selftest green in gate 14, MG-1807 run 20261228T230637Z) Check test honesty (`mg_repo_check test-honesty`, existing mg_core_tests runner, no new driver) and the interface index (`-DMODE=check`, 0 defects, nothing new); no CMake script added
- [X] T013 (test log: gate 22 on b40115a3d4, C:/GIT/MidiGenesis/.claude/worktrees/gate/.autonomy/evidence/MG-1807/20261230T111809Z/test-product.log, sha256 67e8e96f51, built and all Passed: backlog.cap_0034.ac01 no. 6219, ac02 no. 6220, ac03 no. 6221, core.online_offer_consent_declined no. 6123, governance.interface_index no. 872, governance.r6_test_honesty no. 4573; the plan's Results are these lines) Build mg_core_tests through the build token, run the test regex above, fill plan Results in specs/1320-mg-1320-privacy-provider-consent-store-and-dialog-operator-guard/plan.md, delete RESUME.md

## Phase 7: Outside converge 2026-12-25

- [x] T014 (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861: "Use <model>" as an allow control, `later_focus` at line 452, `other_texts`, compared with the real windows; test_mg1320_consent_windows and backlog.cap_0034.ac01_enumerate_consent_flows green in gate 14, MG-1807 run 20261228T230637Z) Correct tests/resources/privacy/consent-entry-points.json: "Use <model>" as an allow control, `later_focus`, Tab order of Connect Claude, `factoryApprove`, `factory consent`, the local (5) and local-network (3) text numbers, the shown wording of the two message boxes (FR-012, FR-013)
- [x] T015 (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861: consentdialog.cpp:56 and connect_claude_dialog.cpp:220; test_mg1320_consent_windows green in gate 14, MG-1807 run 20261228T230637Z) First focus: src/gui/consentdialog.cpp on Do not allow; src/gui/connect_claude_dialog.cpp on Cancel when "Use <model>" is offered (FR-011)
- [x] T016 (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861: in-memory planted copies of the register, 17 kinds; backlog.cap_0034.ac02_plant_preselected_consent green in gate 14, MG-1807 run 20261228T230637Z) Extend tests/core_standalone/consent_entry_points_check.cpp: all allow controls, `later_focus`, `other_texts`, controls and commands present in the code, and a planted fault for each (FR-012, FR-013)
- [ ] T017 tests/gui/test_mg1320_consent_windows.cpp: the register against the real windows with real key presses (FR-014); planted fault: the focus back on "Use <model>" and on the scope choice, both red 2026-12-30: the test passed in gate 22 (test_mg1320_consent_windows, no. 1897); the planted faults need the owner's yes.
- [x] T018 (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861; every name of the regex, backlog.cap_0034.ac01-ac03, test_mg1320_consent_windows, test_consent_dialog and test_connect_claude_dialog, green in gate 14, MG-1807 run 20261228T230637Z, test-product.log sha256 a774eb993d) Run `^(backlog\.cap_0034\..*|test_mg1320_consent_windows|test_consent_dialog|test_connect_claude_dialog)$` and keep the log

## Dependencies

T002 → T003 → T004 → T005 → T006 (US1) → T007 → T008 (US2) → T009 → T010 (US3) → T011..T013.
All story tasks edit one file, so they run in order; T003 (register) and T004 (loader) can overlap [P] once T002 is done.

## Strategy

MVP is US1 + US2 (the enumeration and the planted preselection, the two halves of the acceptance). US3 adds the review
record. The window test (T017) is part of this feature since 2026-12-25.
