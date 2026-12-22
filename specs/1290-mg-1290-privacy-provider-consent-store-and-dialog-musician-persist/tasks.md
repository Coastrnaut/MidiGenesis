# Tasks: MG-1290 Rights answer record apart from send consent

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/consent-rights.md.

**Feature test regex**: `^(backlog\.mg_1290\.ac01_rights_answer|backlog\.r8_257\.ac01|cli\.r6_consent_single_store|cli\.r6_parity_execute|governance\.interface_index)$`

**Planted faults** (research.md R4), modes of `rights_answer_check`:
- F1 a view rule that reports a rights answer "yes" whenever a song send grant exists -> the "not answered" assertion fails.
- F2 a writer that returns ok without writing -> the reopened store has no answer -> fails.

Scratch store only (`MIDIGENESIS_CONSENT_STORE` set to a temp file, never the person's store), in-memory and temp-folder
songs, 0 outbound connections, 0 USD, no credentials.

## Phase 1: Foundational (store)

- [ ] T001 Add `RightsAnswer {project, anchor, origin, answer, statement, actor, recordedAt}` and `ConsentSnapshot::rightsAnswers` to include/midigenesis/workspace/consent_store.h; `answer` "yes"|"no", `origin` non-empty, unique by (project, anchor, origin)
- [ ] T002 In src/workspace/consent_store.cpp `load` (line 215) read `rights_answers` when it is an array (skip malformed entries; absent = empty) and in `serialize` (line 107) write it sorted by project, anchor, origin only when not empty
- [ ] T003 Add `recordRightsAnswer`, `clearRightsAnswer` and `findRightsAnswer` to consent_store.h/.cpp: refuse empty origin `ws.consent.not_imported` and other answers `ws.consent.rights_answer`; anchor as `recordSongConsent` (line 378); replace the one record; never touch `grants`; `findRightsAnswer` on a song without anchor returns nullopt and writes nothing
- [ ] T004 Leave `rightsAnswers` untouched in `revokeAll` (line 329) and `revokeProvider` (line 321) in src/workspace/consent_store.cpp

## Phase 2: User Story 1 - Record yes or no (P1)

- [ ] T005 [US1] Add `cmdConsentRights` to src/cli/studio/studio_provider.cpp beside `cmdConsentRecord` (line 593): origin from `ai::sendrights::materialOf(head)`; own material `studio.rights.not_imported`; exactly one of `--answer yes|no` and `--clear` else `studio.usage.params`; `--dry-run` gives `would_record`/`would_clear` and writes nothing; result per contracts/consent-rights.md
- [ ] T006 [US1] Add the `consent rights` row next to the rows at studio_provider.cpp:883-900 (mutating, with an example) and regenerate tests/resources/generated/reference/interfaces/interface-index.json
- [ ] T006a [US1] Add `{"studio.rights.not_imported", kExitRefused}` to the exact-code table in src/cli/studio/studio_core.cpp (beside line 104) so it is never mapped by `studio.consent.*` (exit 8)
- [ ] T007 [P] [US1] Add tests/cli/studio/parity/scripts/consent-rights.jsonl and its entry in tests/cli/studio/parity/scripts/scripts.json (exit 7, `studio.host.no_persistent_store`, as `consent record` at line 12)

## Phase 3: User Story 2 - Read next to the send scope (P1)

- [ ] T008 [US2] Extend `cmdConsentShow` (studio_provider.cpp:561) with `rights {imported, origin, answer "yes"|"no"|"not_answered"|null, statement, actor, recorded_at, note}`; `consents` and `provider_grants` unchanged; the answer comes only from `findRightsAnswer`, never from a grant

## Phase 4: Tests

- [ ] T009 Add tests/cli/studio/consent/rights_answer_check.cpp: an imported song (metadata source smf-import) and an own song; record no, reopen, read no; record yes, read yes; own song refused (`studio.rights.not_imported`, exit 7), store unchanged; a second song with the same origin and a new project id reads `not_answered`; mock send scope with no answer reads `not_answered`; answer yes with no scope reads every scope `recorded: false`; revokeAll keeps the answer; recording an answer leaves `grants` byte-equal; an older store file (fixture without `rights_answers`) is byte-equal after a load and a send-consent read; damaged store refused; plants F1, F2 (`--plant F1|F2`)
- [ ] T010 Register `backlog.mg_1290.ac01_rights_answer` in tests/cli/studio/consent/consent.cmake inside the same Qt-build guard as `cli.r6_consent_single_store` (lines 4-10): `mg_test_program(mg_qt_tests r6_consent_rights_answer ...)`, linking mg_studio_cli and mg_core, `PASS_REGULAR_EXPRESSION "rights_answer_check: OK"`, TIMEOUT 300, scratch work dir under CMAKE_CURRENT_BINARY_DIR

## Phase 5: User Story 3 - studio-window split MG-1290-gui (P2, separate id)

- [ ] T011 [US3] Add `rightsAnswer(song, origin)` and `recordRightsAnswer(song, origin, answer)` to the facade in include/midigenesis/qt/consent.h and src/qt/consent.cpp (forward to T003)
- [ ] T012 [US3] In src/gui/consentdialog.h/.cpp ask the rights question for imported material (default not answered) and write yes or no in `requestConsent` (consentdialog.cpp:72) through T011, whether or not sending is allowed
- [ ] T013 [US3] Offscreen dialog test (QT_QPA_PLATFORM=offscreen, timeout): "no" + "Do not allow" leaves rights no and no grant; planted dialog that asks but does not write fails

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006; T007 parallel after T005; T008 after T003; T009 -> T010 after T008.
MG-1290-gui (T011-T013) after T003, on its own id.

## Implementation Strategy

MG-1290a = T001-T010 (~2.5 h); MG-1290-gui = T011-T013 (~1.5 h).
