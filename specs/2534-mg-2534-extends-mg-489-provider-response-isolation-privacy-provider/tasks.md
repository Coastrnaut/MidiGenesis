# Tasks: A rejected model answer leaves the song untouched (MG-2534)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/response-containment.md

**Test regex (targeted run)**: `^(backlog\.r8_261\.ac0[1-6]|backlog\.r8_261\.ac01_http_redirect|test_response_isolation|test_response_isolation_chain|test_result_ingestion|test_mcp_role_ingestion|core\.result_ingestion|backlog\.cap_0072\.ac01_enforce_host_allowlist_redirect|governance\.(interface_index|r6_test_honesty))$`

## Phase 1: Setup

- [X] T001 Write RESUME.md (stage, open tasks) in specs/2534-mg-2534-extends-mg-489-provider-response-isolation-privacy-provider/RESUME.md (moved out of the repository to C:/GIT/MidiGenesis-tmp/spec6-logs/gate-1-clean/MG-2534/RESUME.md)

Note from the hand-over note, word for word: "2026-12-22 20:10 EST: the written tasks were read against the tree and ticked; open: T006, T020 (build, catalogue regeneration and the targeted run; nothing built or run yet after the merge of main ddf6e82066)."

## Phase 2: Foundational

- [X] T002 Add `songFingerprint(const ws::WorkspaceService&)` returning canonical JSON bytes ("head, sorted branches with heads, per track the notes sorted by stable id with pitch, start, duration, velocity, locked; track, chord, section and region locks"; never stored) in include/midigenesis/workspace/song_fingerprint.h and src/workspace/song_fingerprint.cpp; add the source to the mg_core source list in src/CMakeLists.txt (or the workspace sources file that lists service.cpp)
- [X] T003 Create tests/core_standalone/response_containment_check.cpp with a case dispatcher (`ac01`..`ac06`), a planted workspace helper (song with a locked track, a locked note, a locked section and a region lock) and a scripted mock provider labelled mock; prints "response_containment_check: OK" per case; no network object, no credential

## Phase 3: User Story 1 - a rejected answer changes nothing (P1)

**Independent test**: `backlog.r8_261.ac02`, `backlog.r8_261.ac04`

- [X] T004 [US1] Case `ac02` in tests/core_standalone/response_containment_check.cpp: for injection, unexpected tool, malformed JSON, oversized, a locked-note patch and an out-of-scope bar patch, run `ingestRoleResult` (src/orchestration/result_ingestion.cpp:721) and, for tool runs, `ingestToolRun` (result_ingestion.cpp:787); assert Quarantined with the typed code and `songFingerprint` byte-identical before/after, and no candidate branch created
- [X] T005 [US1] Case `ac04`: a scripted mock of kind local-compatible returns a role result with 40 note additions whose 31st gives its pitch as a string (a schema mismatch); assert a typed refusal, zero notes applied, note count and values unchanged (fingerprint), and a MaxTokens stop is quarantined as `ingest.provider` and never repaired
- [ ] T006 [US1] If T004/T005 find any partial write, fix it in src/orchestration/result_ingestion.cpp or src/orchestration/candidate_store.cpp so the answer is applied whole or not at all (FR-005); otherwise record "no change needed" in plan Results

## Phase 4: User Story 2 - a critique-only role cannot edit (P1)

**Independent test**: `backlog.r8_261.ac03`

- [X] T007 [US2] Add `bool roleMayPropose(std::string_view role)` to include/midigenesis/orchestration/role.h and its implementation beside `findRoleProfile` (grep src/orchestration for it): false only when `findRoleProfile(role)` is non-null and `proposesChanges` is false; unknown ids return true (old route)
- [X] T008 [US2] In `ingestRoleResultJson` (src/orchestration/result_ingestion.cpp:651) quarantine a non-empty `patch` with issue `ingest.role_action` at path "/patch" and fixed message "this role does not propose changes" when `!roleMayPropose(scope.role)`; summary-only results unchanged
- [X] T009 [US2] In `propose` (src/orchestration/song_tools.cpp:597) return error `orch.songtool.not_permitted` before the sink is called when `!roleMayPropose(t.role)`
- [X] T010 [US2] Case `ac03`: the independent critic with a patch in its final result (quarantined `ingest.role_action`), the critic calling `song.propose_change` through a deliberately wrong tool set via `runToolLoop` (error result, nothing staged), the critic's summary-only result (Summarized), and an unknown role "tester" proposing (old route); workspace fingerprint unchanged in the refused cases

## Phase 5: User Story 3 - two unoffered-tool layers on every route, redirects refused (P2)

**Independent test**: `backlog.r8_261.ac01`, `backlog.r8_261.ac01_http_redirect`

- [X] T011 [P] [US3] Add `providerRouteTable()` and `missingRoutes()` in include/midigenesis/ai/provider_routes.h and src/ai/provider/provider_routes.cpp with rows `claude_messages`, `claude_batch`, `claude_models`, `local_server`, `local_detect`, `claude_cli`, `mcp_role_tools` ("transport guarded_http | cli_process | mcp_stdio; isolation_layer always true; dispatch_layer tool_loop | ingest_tool_run | ingest_role_result; redirect_surface true only for guarded_http"); every `LiveRoute` (include/midigenesis/ai/live_call_guard.h:24) and `SendRoute` (include/midigenesis/ai/send_report.h:18) value maps to a row; add the source to the mg_core source list
- [X] T012 [US3] Case `ac01`: `missingRoutes()` empty; for each row an answer calling an unoffered tool is denied by `isolateResponse` (`response.unexpected_tool`) and, fed to the row's dispatch layer without the factory chain, by `runToolLoop` (`tool.unknown`, src/ai/provider/toolloop.cpp:150) or `ingestToolRun`/`ingestRoleResult` (`ingest.tool_call`); the tool handler counter stays 0
- [X] T013 [US3] (moved to the split id proposed in plan Splits, "http-redirect-per-adapter"; not built here) Add test function `everyHttpRouteRefusesRedirect` to tests/qt/test_redirect_allowlist.cpp: a fake server on 127.0.0.1 answers 302 to another host for the Claude Messages adapter (src/qt/claude.cpp), the batch adapter (src/qt/claude_batch.cpp), the models/connect port (src/qt/claude_connect_service.cpp, real guarded transport, not the injected one), the local server adapter (src/qt/localserver.cpp) and local detection (src/qt/local_detect.cpp); each fails with `net.redirect`, names the target host, and the server saw exactly one request; fake keys only
- [X] T014 [US3] (moved with T013 to the same split; not built here) Register `backlog.r8_261.ac01_http_redirect` (`mg_qt_tests test_redirect_allowlist everyHttpRouteRefusesRedirect`, offscreen environment as the cap_0072 row, TIMEOUT 300) in tests/qt/CMakeLists.txt

## Phase 6: User Story 4 - correction offer (P2)

**Independent test**: `backlog.r8_261.ac05`

- [X] T015 [US4] Add `CorrectionOffer`, `correctionOfferFor(const IngestResult&, std::string baseToken)` and `askAgainRequest(const CorrectionOffer&, const TaskActor&, std::string_view headToken, bool decided)` in include/midigenesis/orchestration/correction_offer.h and src/orchestration/correction_offer.cpp: lines from `formatIngestIssueLines` ("<= 20 fixed lines", never model text), actions ask_again, edit_by_hand, discard; errors `orch.correction.accepted` (result not quarantined), `orch.correction.not_permitted` (not the person), `ws.service.stale` (head != base), `orch.correction.decided`; returns the request text only and sends nothing: the caller hands it to the existing role request path, which records it before sending and shows consent, budget and outbound content as for any call (no new send path); add the source to the mg_core source list
- [X] T016 [US4] Case `ac05`: offers for each quarantine kind carry the code and no substring of the planted model text; agent actor refused; moved head refused; decided offer refused; the scripted mock's send counter stays 0

## Phase 7: User Story 5 - repair bound with isolation (P3)

**Independent test**: `backlog.r8_261.ac06`

- [X] T017 [US5] Case `ac06`: through a test-local wrapper provider that applies `isolateResponse` exactly as the factory's `ValidatingProvider` does (src/qt/provider_factory.cpp:21-35; the factory itself is Qt, so the Qt-free check mirrors it and `test_response_isolation_chain` stays the factory-level regression) over the scripted mock, call `requestPlanStructured` (src/ai/provider/structured.cpp) with maxAttempts 2: meaning failure then valid plan -> accepted after 2 sends; two failures -> typed failure after 2 sends; injection -> exactly 1 send and usage kept

## Phase 8: Polish

- [X] T018 Register `backlog.r8_261.ac01`..`backlog.r8_261.ac06` in tests/privacy_provider.cmake (`mg_test_program(mg_core_tests response_containment_check core_standalone/response_containment_check.cpp)`, PASS_REGULAR_EXPRESSION "response_containment_check: OK", TIMEOUT 300); add rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv where the core filter drops them; add a honesty entry in tests/r6/end_user_paths/honesty-reasons.json for the new driver program
- [X] T019 Document the new codes in docs/guides/privacy-security.md (response isolation section)
- [ ] T020 Build the needed targets, run the test regex above, run `governance.interface_index` (no new CLI/MCP name expected), fill plan Results in specs/2534-mg-2534-extends-mg-489-provider-response-isolation-privacy-provider/plan.md

## Dependencies

T002, T003 -> all stories. US2 T008/T009 need T007. US3 T012 needs T011; T013 independent of T011. US4 T016 needs T015.
T018..T020 after all stories. Parallel: T011 and T013 touch different files; cases in response_containment_check.cpp are
sequential edits of one file.

## Strategy

MVP is US1 + US2 (AC-2, AC-3, AC-4). US3 adds AC-1, US4 AC-5, US5 AC-6. Splits: the studio window display of the
correction offer (src/gui) needs a new id in the studio window slot; if the estimate exceeds 3 h, US3 (T011..T014)
moves to its own id.

## Phase 9: Convergence

- [ ] T021 Wire correctionOfferFor into the studio's quarantined-result display and route the person's "ask again" through askAgainRequest into the ordinary role request path (consent, budget, outbound content shown, recorded before send), per FR-008/FR-009/SC-004 (missing)
- [x] T022 (gate 32, run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: tests no. 1512, 1587 and 1591 Passed; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, block 3, kept as reads-nightB3-fixed-1230.md, sha256 fd8a6bc80f. The local detection test checks that no request leaves the probed port, not the code net.redirect or a count of one) Register the per-adapter redirect test (Messages, batch, models/connect, local server, local detect each fail with `net.redirect`, one request seen) in the gate, or bind the split id named in plan.md, per FR-003/SC-003 (missing)
- [ ] T023 Record the T006 outcome ("no change needed" or the fix) and the T020 run results in plan.md, per FR-005 (partial)

## Gate 4c review (2026-12-25)

- T006 and T023 stay open: backlog.r8_261.ac02 and ac04 passed in gate 4c (no partial write seen), but plan.md has no Results section recording that outcome.
- T020 stays open: the build and the r8_261.ac01-ac06 and governance.interface_index tests passed in gate 4c, but the plan Results it asks for were never written.
- T021 and T022 stay open: unbuilt (correction offer not wired into the studio; per-adapter redirect test not registered); converge.md lists 5 gaps.
