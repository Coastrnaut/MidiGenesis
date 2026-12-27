# Tasks: The kept record of an AI session is stored with the song and listed under Tools > Transcripts (MG-4207)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/studio-session-record.md, quickstart.md
**Tests**: requested (ledger AC-1 planted fault; lead rule: tests first, each against a named planted fault).
**Runs**: writing only (lead, 2026-12-22). T024 is the owed run in the shared build. Test regex (plan.md):
`^(core\.mg4207_session_record_standalone|test_mg4207_session_record|test_transcript_controls|core\.transcript_vault_standalone|core\.provider_audit_standalone|test_audit|test_provider_factory)$`

Paths: A = src/ai/consent/audit.cpp, AH = include/midigenesis/ai/audit.h, PA = src/workspace/provider_audit.cpp,
PAH = include/midigenesis/workspace/provider_audit.h, TV = src/workspace/transcripts.cpp,
TVH = include/midigenesis/workspace/transcripts.h, PF = src/qt/provider_factory.cpp, PFH =
include/midigenesis/qt/provider_factory.h, MW = src/gui/mainwindow.cpp, MWH = src/gui/mainwindow.h, TC =
src/gui/transcript_controls.cpp, TCH = src/gui/transcript_controls.h, CS = tests/core_standalone/
mg4207_session_record_check.cpp, ST = tests/gui/test_mg4207_session_record.cpp.

## Phase 1: Setup

- [X] T001 Register the core check in tests/workspace/CMakeLists.txt (paths there are relative to tests/): `mg_test_program(mg_core_tests mg4207_session_record_check core_standalone/mg4207_session_record_check.cpp)`, `target_link_libraries(mg4207_session_record_check PRIVATE mg_core)`, `mg_apply_flags(mg4207_session_record_check)`, `add_test(NAME core.mg4207_session_record_standalone ...)` with `PASS_REGULAR_EXPRESSION "mg4207_session_record_check: OK"`; confirm ST is picked up by the gui/test_*.cpp glob in tests/qt/CMakeLists.txt (no change there); note in the T024 run line that a new configure is needed

## Phase 2: Tests first (each names the fault it catches)

- [X] T002 [P] In CS, `keptTextIsRedactedAndAnswerHasToolLines`: `keptTranscript(req, resp, policy)` with a core `mg::ai::PrivacyPolicy` that names the planted account name as a personal term (the check links mg_core only; the studio test T010 uses the real default policy), and a planted path, e-mail address and account name in the request, a tool call and a tool result; `keptAnswerText` gives the answer then `tool_call <name> <id>: <redacted input>`; none of the three planted values appears (fault: the builder is private to RecordingProvider, so the song would get an unredacted copy) (FR-002, SC-003)
- [X] T003 [P] In CS, `recordedHookRunsOncePerAppendedRow`: a `PersistentAuditProvider` over an in-memory store with `setRecordedHook`; one send gives one row and one hook call with that row's seq; a failed append calls no hook and leaves the response unchanged (fault: no hook, nothing reaches the vault) (FR-001, FR-011)
- [X] T004 [P] In CS, `keepExchangeTranscriptFollowsTheSwitch`: with the vault switched off `keepExchangeTranscript` returns false and writes no transcript row; switched on with a test cipher it writes exactly one, encrypted (stored bytes differ from the plain text), expiry = created + retention days; a second keep for the same seq is refused and the first stays (fault: off still writes text) (FR-002, FR-003, Edge Cases)
- [X] T005 [P] Replaced by T033; not built. (It was `linkLatestOpenExchangeLinksTheNewestUnlinked` in CS, for a rule that is gone.)
- [X] T006 [P] In CS, `openOnUsePortsOpenPerCall`: `OpenOnUseAuditPort` and `OpenOnUseTranscriptPort` over a song folder append and list with one connection per call; the read-only transcript port lists and refuses deletes (fault: a held connection blocks the writer) (FR-005)
- [X] T007 [US1] In ST, `sessionExchangeIsKeptAndListed` (the person's way): MainWindow offscreen over a song folder; Tools > Transcripts opens `transcriptControlsDialog` for the song (fault: "no workspace project is open"); switch "Keep encrypted transcripts" on; one composer-session request through the studio's chain with the scripted mock adapter (`providerFactory().setAdapterBuilder`); the song holds 1 provider_audit row and, on Windows, 1 kept transcript, and the reopened dialog lists 1 row with creation and expiry time; elsewhere 0 kept and the cipher reason shown (planted fault: the factory never adds `persistent_audit`, so 0 rows) (US1 AS1-2, SC-001)
- [X] T008 [US2] In ST, `transcriptsOffKeepNothingAndSayWhy`: default off; one exchange gives 1 row and 0 kept transcripts; `transcriptEmptyLabel` says transcripts are off (contract text); switched on with none kept it says none kept yet (fault: the list shows an empty table with no reason) (US2 AS1-3, SC-002, FR-006)
- [X] T009 [US1] In ST, `readOnlySongRecordsNothing`: the song locked by another writer; the exchange still shows its answer; 0 rows and 0 transcripts written; Tools > Transcripts opens read-only with the reason, and the status line says once that nothing is kept (fault: a read-only instance writes rows) (US1 AS3, FR-001, FR-005)
- [X] T010 [US3] In ST, `keptTextHoldsNoPlantedValue` (Windows only, skipped elsewhere with the reason): an exchange whose request and tool call hold a path, an e-mail address and the account name; the decrypted kept text holds none; the transcript table's stored bytes hold no plain words (the whole folder is not searched: the contextual action's record keeps the person's words by design, MG-3551) (fault: the unredacted response is kept) (US3 AS1, SC-003)
- [X] T011 [US3] In ST, `expiredTranscriptsGoAtOpenAndHourly`: plant a kept transcript with an expiry in the past; reopening the song removes it and the status line says "1 expired transcript(s) removed"; the `workspaceTranscriptExpiryTimer` exists with a 60-minute interval and its slot removes a second planted one; the song's version and the row stay (fault: expiry is never called) (US3 AS2-3, FR-007, SC-004)
- [X] T012 [US3] In ST, `portableArchiveLeavesTranscriptsOut`: export the song with default options; the archive holds no transcript row and no transcript setting (asserts the unchanged MG-491 rule) (US3 AS4, FR-008)
- [X] T013 [US4] In ST, `deletingAKeptTranscriptChangesNoMusic`: delete the kept transcript in the dialog; the head version's score fingerprint, the version count and the row stay (US4 AS1, FR-009, SC-005)
- [X] T014 [US5] In ST, `approvalLinksTheAcceptedScore`: see T033 for what the case does now (US5 AS1-3, FR-010, SC-006). Opened again on 2026-12-23: this case has never passed in a run (red in t8.ctest.log); it was ticked when it was written. First passed on 2026-12-23 after it was rewritten: full53.ctest.log and full53-cases.log in C:/GIT/MidiGenesis-tmp/spec6-logs/one-answer, tip 5c8867df96.

- [X] T026 [US1] In ST, `storeUnavailableIsNamedNotRetried`: the song database is held open for writing by the test during the exchange (or the store factory is made to fail); the answer is shown unchanged, the status line says "Not kept with the song: the exchange (<code>)" once, and no second send or write follows (fault: the failure is silent or retried) (Edge Cases, FR-011)

**Runs these ticks rest on (checked 2026-12-23).** T002-T014, T026 and T028-T029 were ticked when they were written, before
any run. The first run that shows each case is `C:/GIT/MidiGenesis-tmp/spec6-logs/one-answer/t8.ctest.log` (52 of 53):
`core.mg4207_session_record_standalone` passed (T002-T004, T006, the core case of T027), and `test_mg4207_session_record`
lists PASS for the cases of T007-T013, T026, T028 and T029 and FAIL for `approvalLinksTheAcceptedScore`. The planted
faults named in the tasks are still to be run; no tick here claims one.

## Phase 3: Foundational (core; blocks the studio stories)

- [X] T015 In AH and A, make the MG-4171 builder public as `keptTranscript(req, resp, policy)` (RecordingProvider calls it) and add `keptAnswerText(transcript)` (answer text, then one `tool_call <name> <id>: <redacted input>` line per kept tool call) (FR-002)
- [X] T016 In PAH and PA, add `OpenOnUseAuditPort` (one store connection per append, as `OpenOnUseBudgetPort`), `PersistentAuditProvider::setRecordedHook(hook)` (seq, request, response; called only after a successful append; never alters the response) and `linkLatestOpenExchange(store, sessionLabel, link)` returning the linked seq or none (FR-001, FR-010, FR-011)
- [X] T017 In TVH and TV, add `keepExchangeTranscript(store, seq, req, resp, policy, cipher)` (false when off and nothing done; true when kept; vault errors otherwise) and `OpenOnUseTranscriptPort` (one connection per call; read-only mode refuses changes) (FR-002, FR-003, FR-005)

## Phase 4: User Story 1 - kept with the song and listed (P1) MVP

- [X] T018 [US1] In PFH and PF, add `PersistentAudit::onRecorded` (seq, request, response, the chain's privacy policy) and pass it to the `persistent_audit` layer through `setRecordedHook` (FR-001)
- [X] T019 [US1] In MWH and MW, add `applySessionRecord(o, role)` called from `applySpendSafety` for both chains: when `doc_->workerStoreFactory()` is set, set `o.persistentAudit` with an `OpenOnUseAuditPort`, the studio session label and role, and an `onRecorded` that calls `keepExchangeTranscript` with `qt::makePlatformTranscriptCipher()`; a read-only song sets nothing and names it once on the status line; failures go to the status line as "Not kept with the song: <what> (<code>)", never retried (FR-001, FR-002, FR-005, FR-011)
- [X] T020 [US1] In MW, Tools > Transcripts builds an `OpenOnUseTranscriptPort` on demand for the open song (read-only for a read-only song) instead of needing `transcriptPort_`; a legacy project keeps the existing message (FR-005, Edge Cases)

## Phase 5: User Story 2 - off keeps nothing, the list says why (P1)

- [X] T021 [US2] In TCH and TC, add `transcriptEmptyLabel` with the three contract texts, `setEncryptionAvailable(bool)` and `emptyReasonText()`; MW passes whether the platform cipher is available (FR-006, US2 AS4)

## Phase 6: User Stories 3-5 (expiry, deletion, accepted score)

- [X] T022 [US3] In MWH and MW, add `expireWorkspaceTranscripts()` (the open song only; nothing when none is open) called on `projectOpened` and after the start attach, and the 60-minute `workspaceTranscriptExpiryTimer`; the count goes to the status line with the contract text; `sessionRecordNote()` for tests (the last status-line note of the session record) (FR-007)
- [X] T023 [US5] In MW, on `ComposerSessionService::aiChangeDecided(true)` call `linkAcceptedScore()`: read the active branch head with `workspaceService()->snapshot(branch)` and link its `scoreHash` and revision id through `linkLatestOpenExchange` for this studio session; none left: nothing; a failure goes to the status line (FR-010, FR-011)

## Phase 7: Polish

- [X] T024 (2026-12-24, group 2, slot-2b at the group branch: `ctest -N` listed the regex first; 12 of its 14 names are tests and all passed, group-logs/g2/test-3.log; `core.archive_open_report.*` and `import_locked_transcript_check` name no test: their tests are backlog.r8_262.* and backlog.cap_0022.ac01_import_archive_locked_transcript, run in the group's final run) Owed run in the shared build (new configure needed for T001): `ctest -R` with the regex above, `QT_QPA_PLATFORM=offscreen`, `--timeout 900`; look at `ctest -N` first; report the results to the lead
- [X] T025 (2026-12-24, group 2: the table is in converge.md (rule 5b), a first look; .specify/feature.json equals main's) Converge table in analysis.md: each FR, SC and AC with the file and line or the test that meets it, or the gap; restore .specify/feature.json to main's value

## Dependencies

T001 before T002-T014 compile. Tests T002-T014 are written first; T015-T017 (core) make T002-T006 pass; T018-T020
make T007, T009 and T026 pass; T021 makes T008 pass; T022 makes T011 pass; T023 makes T014 pass; T010, T012 and T013 need
T018-T020. US1 is the MVP; US2-US5 build on its binding (T019).

## Parallel examples

T002-T006 (one file, separate functions) together; T007-T014 (one file) together after T001. T015, T016 and T017 touch
separate files and run in parallel.

## Implementation strategy

MVP: Phase 2 tests, then T015-T020 (the planted fault: nothing is recorded with the song). Then T021, T022, T023.
One commit per phase; no build now.

## Phase 8: Convergence

- [X] T027 In MW `pa.onRecorded`, keep no transcript for an exchange with neither request nor answer text (no turn text, no tool call or result, empty answer), and add a CS case for it per Edge Cases (a failed or refused exchange) (partial)
- [X] T028 In ST, add `transcriptSaveFailureIsNamed`: a planted vault refusal (a second keep for the same row, or a failing cipher seam) leaves the recorded row, keeps no text and puts "Not kept with the song: the transcript (ws.transcript.<code>)" on the status line per Edge Cases (saving the transcript fails) and FR-011 (partial)
- [X] T029 In ST, add `failedExchangeIsRecorded`: a MOCK answer that fails (overloaded) gives 1 row with outcome failed and, with transcripts on and Windows, 1 kept transcript holding the redacted request only per Edge Cases (a failed exchange) and FR-001 (partial)

## Phase 9: Lead correction of FR-010 (2026-12-22)

- [X] T030 [US5] In P and PA, `StructuredResponse::recordedExchange` (set after a stored row, never sent, hashed or shown); remove `linkLatestOpenExchange` (it replaces T016's link part) (FR-010)
- [X] T031 [US5] In R and C, keep the used answer's exchange in `Provenance::exchange` (single request; the tool loop's last answer) and copy it into `ProposalAuthor::exchange` for a provider's change only (FR-010)
- [X] T032 [US5] In CSV and MW, `ComposerSessionService::approvedAuthor()` (nullopt for a saved session's change); `linkAcceptedScore()` links exactly the carried exchange, links nothing for an offline change, and for a provider's change without a known exchange says "The accepted score is not linked: the AI exchange this change came from is not known." (it replaces T023's rule) (FR-010, FR-011)
- [X] T033 [US5] Tests: CS `authorCarriesItsOwnExchangeOnly` and the response's row in `recordedHookRunsOncePerAppendedRow` (they replace T005); ST `approvalLinksTheAcceptedScore` rewritten: a paid exchange waits unlinked, an offline change is approved and nothing is linked, then the provider's own change is approved and exactly its exchange is linked (planted fault: the newest-unlinked rule) (US5 AS1-3, SC-006). Opened again on 2026-12-23: `approvalLinksTheAcceptedScore` has never passed in a run (red in t8.ctest.log); the core half passed there. First passed on 2026-12-23: the same logs as T014.

## Phase 10: The record without text (independent reading of 2026-12-22, AC-2 to AC-4)

- [X] T034 (2026-12-24, group 2: both passed, group-logs/g2/test-3.log; plants run: only transcripts go (g2-a) and the window neither tells nor deletes (g2-c), both red; "a number given twice" and "music goes with them" not planted, see converge.md) [US4] CS `removingRecordsTakesBothKindsAndNoMusic` (planted faults: only transcripts go; a number is given twice; music goes with them) and ST `recordsWithoutTextAreToldAndDeleted` (planted fault: the window neither tells nor deletes) (FR-013, FR-014, SC-008)
- [X] T035 (2026-12-24, group 2: test_workspace_portable_transcripts and test_mg4207_session_record passed, test-3.log; plant g2-b (the default archive keeps the records) turned defaultArchiveCarriesNoTranscript and portableArchiveLeavesTranscriptsOut red) [US3] tests/workspace_qt/test_workspace_portable_transcripts.cpp: the finished default archive holds no record (planted fault: today's archive does; control: the protected one), `archiveMadeEarlierStillOpens`, `deletingRecordsOnAFileKeepsEveryVersion`; ST `portableArchiveLeavesTranscriptsOut` looks into the finished file (FR-008, SC-007)
- [X] T036 (2026-12-24, group 2: code on main, built and run with T035) [US3] `kExchangeRecordsExclusion` in include/midigenesis/workspace/backup.h, src/workspace/backup.cpp, src/workspace/archive.cpp and src/workspace_qt/sqlite_store.cpp; the report line in src/workspace/archive_open_report.cpp and src/cli_ws/ws_cli.cpp; the export message in src/gui/mainwindow.cpp (FR-008)
- [X] T037 (2026-12-24, group 2: code on main, built and run with T034) [US4] `eraseProviderAudit` in src/workspace/store.cpp and src/workspace_qt/sqlite_store.cpp; `exchangeRecords` and `removeRecords` in src/workspace/transcripts.cpp (FR-014)
- [X] T038 (2026-12-24, group 2: test_transcript_controls passed, test-3.log) [US2] Label and button in src/gui/transcript_controls.cpp; tab order case in tests/gui/test_transcript_controls.cpp (FR-013, FR-014)
- [X] T039 docs/guides/privacy-security.md, docs/guides/ai-composer.md, docs/cli/README.md (FR-008, FR-014) (2026-12-24, by reading: privacy-security.md:367, :381, :611, :637, :673; ai-composer.md:1371-1372; docs/cli/README.md:3427)

## Phase 11: The second reading (2026-12-23)

- [X] T040 (2026-12-24, group 2: passed, test-3.log; plant g2-d (a provider's change links the newest row) turned it red at the row written before the approval, which stayed unlinked in the clean run) [US5] ST `approvalLinksTheAcceptedScore`: before the provider's own change is approved, one more row is written; it stays unlinked (planted fault: a provider's change links the newest row) (FR-010, SC-006). Written on 2026-12-23, not run yet.

Note (2026-12-23, group 2): read against the code copy at 50da34ec22: T034-T040 are written (tests in
tests/core_standalone/mg4207_session_record_check.cpp, tests/gui/test_mg4207_session_record.cpp and
tests/workspace_qt/test_workspace_portable_transcripts.cpp; kExchangeRecordsExclusion, eraseProviderAudit, exchangeRecords and
removeRecords in the named files; docs/guides/privacy-security.md:367, :384, :611). Their boxes, T024 and T025 stay open until
the joint build and its run; the converge table then goes into converge.md (5b), and .specify/feature.json keeps main's value.
