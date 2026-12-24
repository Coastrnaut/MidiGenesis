# Tasks: MG-1290 Rights answer record apart from send consent

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/consent-rights.md.

**Feature test regex**: `^(backlog\.mg_1290\.ac01_rights_answer|backlog\.r8_257\.ac01|cli\.r6_consent_single_store|cli\.r6_parity_execute|governance\.interface_index|test_send_rights)$`

**Planted faults** (research.md R4), inside `rights_answer_check`:
- F1 a view rule that reports a rights answer "yes" whenever a song send grant exists -> the "not answered" assertion fails.
- F2 a writer that returns ok without writing -> the reopened store has no answer -> fails.

Scratch store only (`MIDIGENESIS_CONSENT_STORE` set to a temp file, never the person's store), in-memory and temp-folder
songs, 0 outbound connections, 0 USD, no credentials.

## Phase 1: Foundational (store)

- [X] T001 Add `RightsAnswer {project, anchor, origin, answer, statement, actor, recordedAt}` and `ConsentSnapshot::rightsAnswers` to include/midigenesis/workspace/consent_store.h; `answer` "yes"|"no", `origin` non-empty, unique by (project, anchor, origin) (reader tick01, 2026-12-24: include/midigenesis/workspace/consent_store.h:86, :99)
- [X] T002 In src/workspace/consent_store.cpp `load` (line 215) read `rights_answers` when it is an array (skip malformed entries; absent = empty) and in `serialize` (line 107) write it sorted by project, anchor, origin only when not empty (reader tick01, 2026-12-24: src/workspace/consent_store.cpp:134-140, :284-286)
- [X] T003 Add `recordRightsAnswer`, `clearRightsAnswer` and `findRightsAnswer` to consent_store.h/.cpp: refuse empty origin `ws.consent.not_imported` (the answer is a yes/no value); anchor as `recordSongConsent` (line 378); replace the one record; never touch `grants`; `findRightsAnswer` on a song without anchor returns nullopt and writes nothing (reader tick01, 2026-12-24: src/workspace/consent_store.cpp:517, :531, :543)
- [X] T004 Leave `rightsAnswers` untouched in `revokeAll` (line 329) and `revokeProvider` (line 321) in src/workspace/consent_store.cpp (reader tick01, 2026-12-24: backlog.mg_1290.ac01_rights_answer Passed, revokeAll keeps the answer rights_answer_check.cpp:195-197)

## Phase 2: User Story 1 - Record yes or no (P1)

- [X] T005 [US1] Add `cmdConsentRights` to src/cli/studio/studio_provider.cpp beside `cmdConsentRecord` (line 593): origin from `ai::sendrights::materialOf(head)`; own material `studio.rights.not_imported`; exactly one of `--answer yes|no` and `--clear` else `studio.usage.params`; `--dry-run` gives `would_record`/`would_clear` and writes nothing; result per contracts/consent-rights.md (reader tick01, 2026-12-24: src/cli/studio/studio_provider.cpp:746-762)
- [X] T006 [US1] Add the `consent rights` row next to the rows at studio_provider.cpp:883-900 (mutating, with an example) and regenerate tests/resources/generated/reference/interfaces/interface-index.json (reader tick01, 2026-12-24: studio_provider.cpp:1305-1316, interface-index.json:8516, governance.interface_index Passed)
- [X] T006a [US1] Add `{"studio.rights.not_imported", kExitRefused}` to the exact-code table in src/cli/studio/studio_core.cpp (beside line 104) so it is never mapped by `studio.consent.*` (exit 8) (reader tick01, 2026-12-24: src/cli/studio/studio_core.cpp:124)
- [X] T007 [P] [US1] Add tests/cli/studio/parity/scripts/consent-rights.jsonl and its entry in tests/cli/studio/parity/scripts/scripts.json (exit 7, `studio.rights.not_imported`: the seed song is not imported), the parity-map entry and the golden case `consent rights` in parity_check.cpp (reader tick01, 2026-12-24: cli.r6_parity_execute Passed; scripts.json:14, parity-map.json:387, parity_check.cpp:870)

## Phase 3: User Story 2 - Read next to the send scope (P1)

- [X] T008 [US2] Extend `cmdConsentShow` (studio_provider.cpp:561) with `rights {imported, origin, answer "yes"|"no"|"not_answered"|null, statement, actor, recorded_at, note}`; `consents` and `provider_grants` unchanged; the answer comes only from `findRightsAnswer`, never from a grant (reader tick01, 2026-12-24: studio_provider.cpp:726-742, :802-807)

## Phase 4: Tests

- [X] T009 Add tests/cli/studio/consent/rights_answer_check.cpp: an imported song (metadata source smf-import) and an own song; record no, reopen, read no; record yes, read yes; own song refused (`studio.rights.not_imported`, exit 7), store unchanged; a second song with the same origin and a new project id reads `not_answered`; mock send scope with no answer reads `not_answered`; answer yes with no scope reads every scope `recorded: false`; revokeAll keeps the answer; recording an answer leaves `grants` byte-equal; an older store file (fixture without `rights_answers`) is byte-equal after a load and a send-consent read; damaged store refused; plants F1, F2 inside the check (reader tick01, 2026-12-24: backlog.mg_1290.ac01_rights_answer Passed; F1 caught rights_answer_check.cpp:151, F2 :203-211)
- [X] T010 Register `backlog.mg_1290.ac01_rights_answer` in tests/cli/studio/consent/consent.cmake inside the same Qt-build guard as `cli.r6_consent_single_store` (lines 4-10): `mg_test_program(mg_qt_tests rights_answer_check ...)`, linking mg_studio_cli and mg_core, `PASS_REGULAR_EXPRESSION "rights_answer_check: OK"`, TIMEOUT 300, scratch work dir under CMAKE_CURRENT_BINARY_DIR (reader tick01, 2026-12-24: tests/cli/studio/consent/consent.cmake:18-22; backlog.mg_1290.ac01_rights_answer Passed)

## Phase 5: User Story 3 - The studio window keeps the answer (P1)

- [X] T011 [US3] Add `rightsAnswer(song, origin)` and `recordRightsAnswer(song, origin, answer)` to the facade in include/midigenesis/qt/consent.h and src/qt/consent.cpp (forward to T003) (reader tick01, 2026-12-24: include/midigenesis/qt/consent.h:81-82, src/qt/consent.cpp:191-197)
- [X] T012 [US3] `AiVerbPanel::setRightsRecorder` in src/gui/ai_verb_panel.h/.cpp: `confirmSend` keeps the answer, Yes or No, before anything is sent; a failed write sends nothing and shows the reason; the question says the answer is kept; src/gui/studio_shell.cpp connects it to the consent store of the window (reader tick01, 2026-12-24: src/gui/ai_verb_panel.h:70, ai_verb_panel.cpp:593-609, studio_shell.cpp:1329)
- [X] T013 [US3] `theAnswerIsKeptApartFromSendConsent` in tests/gui/test_send_rights.cpp: No kept, nothing sent, no grant; Yes kept, one send, no grant; the kept Yes does not answer the next question (it is asked again); the planted dialog that asks but drops the answer leaves nothing to read; a failed write sends nothing (reader tick01, 2026-12-24: test_send_rights Passed, tests/gui/test_send_rights.cpp:227)
- [X] T014 [P] docs/cli/README.md: the command row and what the answer is not (reader tick01, 2026-12-24: docs/cli/README.md:3879, :4717)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006; T007 parallel after T005; T008 after T003; T009 -> T010 after T008;
T011 -> T012 -> T013 after T003.
