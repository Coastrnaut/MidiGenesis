# Tasks: Imported material asks for its send rights on every provider route (MG-4036)

**Input**: spec.md, plan.md, data-model.md, contracts/send-rights-routes.md
**Tests**: requested (AC-1..AC-5; one planted fault per way). This agent writes code and tests but builds and runs
nothing; the lead's combined build runs them.
**Regex**: `^(core\.send_rights|test_send_rights_routes|cli\.studio_critique\.local_qwen|cli\.ws_mcp_send_rights|cli\.ws_mcp_send_rights_live|core\.mcp_song_workspace_standalone|governance\.send_rights_routes|governance\.send_rights_routes_selftest|backlog\.mg2356\.ac0[12]|test_send_rights)$`

## Phase 1: Foundational

- [ ] T001 Rule in include/midigenesis/ai/send_rights.h, src/ai/consent/send_rights.cpp: `Material.songKey`; any non-empty `source` is imported; `RightsBook` (process-wide, thread-safe); `checkRequest`; song record line (`schema, origin, score_hash, song_key, statement, route, at`); `MaterialTaggingProvider`.
- [ ] T002 `std::optional<sendrights::Material> material` as the last member of `ai::StructuredRequest` (include/midigenesis/ai/provider.h), never serialised or hashed.
- [ ] T003 Chain check first in `ProviderChain::send` (src/qt/provider_factory.cpp): `send.rights_unconfirmed` before any layer.
- [ ] T004 Consent gate (src/qt/consent.cpp): imported and not covered gives `consent.rights_required`, whatever grant.

## Phase 2: Every way (US1, US2)

- [ ] T005 [US1] W2 material on `ContextProviderCall` (contextual_actions.h/.cpp, `create`).
- [ ] T006 [US1] W2 question in `ContextActionDialog::createCandidates` (src/gui/context_action_dialog.cpp), hook `setRightsRunner`; record in `<studio data folder>/send-rights.jsonl`.
- [ ] T007 [US1] W2 `StudioAiConnection::contextReply` (src/gui/ai_connection.cpp) copies material onto each request; marker.
- [ ] T008 [US1] W3 `ComposerSessionService::chooseProvider` (src/gui/composer_session.cpp, .h `setRightsPrompter`): ask, record, wrap in `MaterialTaggingProvider`.
- [ ] T009 [US1] W4 `studio critique run --provider local:qwen --send-rights-confirmed` (src/cli/studio/studio_critique.cpp); `studio.consent.send_rights_unconfirmed` exit 8 otherwise.
- [ ] T010 [US1] W5 `studio critique s5a --song`: confirm that its MGL plan never carries an import source (the compiler writes no `source`), so W5 cannot ask; note it in the file header (src/cli/studio/studio_critique_s5a.cpp) and declare it `unmarked-plan` (MG-4320).
- [ ] T011 [US1] Host check in src/cli_ws/studio_host.cpp before its chain; marker.
- [ ] T012 [US1] W6 src/cli_ws/mcp_main.cpp: every branch head at start; `--send-rights-confirmed`; exit 2 otherwise.
- [ ] T013 [US1] Markers in src/qt/cli_studio_route.cpp, src/qt/factory_cli_route.cpp, src/gui/panels.cpp, src/gui/provider_studio.cpp, src/gui/mainwindow.cpp.
- [ ] T014 [US1] Source check tools/repo_check/checks/send_rights_routes.cpp + tests/repo_check/batches/send-rights-routes.cmake (`governance.send_rights_routes`, `_selftest`). Planted: no marker; `material` without `sendrights::`; `checked-by` a missing file.

## Phase 3: Tests per way

- [ ] T015 [P] [US2] `core.send_rights` MG-4036 cases (tests/ai/send_rights_check.cpp). Planted: `covers` ignoring songKey fails "grant for A covers B".
- [ ] T016 [P] [US1] tests/gui/test_send_rights_routes.cpp (`test_send_rights_routes`): chain refuses (adapter 0 calls), covered passes once, own text unchanged (US4); gate with persistent grant gives `consent.rights_required` (US3); W2 and W3 No/Yes; W2 with an unwritable data folder gives `send.rights_record_failed` and 0 calls (FR-009). Planted: chain check removed; W2 material not copied; W3 tag removed.
- [ ] T017 [P] [US1] `cli.studio_critique.local_qwen` case 7 (critique_local_ws_check.cpp): imported without flag exit 8, zero connections; with flag one request. Planted: flag check removed.
- [ ] T018 [P] [US1] `cli.ws_mcp_send_rights` (tests/cli/ws_mcp_send_rights.cmake): imported song exits 2 without the flag; starts with it. Planted: own song needs no flag.
- [ ] T019 [P] Privacy line widened (include/midigenesis/ai/privacy_summary.h); `backlog.mg2356.ac01/ac02`.

## Phase 3b: Reader findings (2026-12-22)

- [ ] T021 [US2] Import mark (FR-014): `Material::importMark`, `newImportMark`, `ImportMarks`/`importMarks()` (memory only, by score hash; include/midigenesis/ai/send_material.h, send_rights.h/.cpp); `RightsBook::covers` compares the mark, or the score when there is none; `StudioDocument::load` and `loadSong` mark every import and every change follows the mark (src/gui/document.cpp). Tests: `core.send_rights` (planted: a grant that ignores the mark) and `test_send_rights_routes` `windowImportsAskAnew` (A Yes, edit of A, import B asks and No sends 0, Undo to A, Open project asks; the mark in no stored version or saved file) and `olderProjectsSaveUnchanged` (own and imported projects open and save byte for byte).
- [ ] T022 [US1] W6 checks the heads before every request and covers its own writes (FR-008; src/cli_ws/mcp_main.cpp, `ServerOptions::songWritten` and `ToolContext::songWritten` in src/mcp, called by song.propose and applied merges or promotions in src/mcp/tools/song_workspace_tools.cpp); docs/cli/README.md names `--send-rights-confirmed`. Test: `cli.ws_mcp_send_rights_live` (A: an import committed while a read-only host runs refuses the next request; B: an unmarked import, `--send-rights-confirmed --grant-propose`, two proposals, the next request served; C: a changed import by another program refused). Planted: a check only at start; the exact-score rule; "every later version is covered".
- [ ] T024 [US2] FR-014 after a restart: `StudioDocument::editing_` (an EditScope around apply, setComposition, beginPreview, accepted previews, stored candidates and plans; cleared for the refresh after a stale refusal); `followImportMark` gives every other unseen version a fresh mark (src/gui/document.h/.cpp). Test: `test_send_rights_routes` `windowMarksAcrossARestart` (restart between runs: import B, Yes, Undo to A asks; restore asks; a branch switch to another import asks; a reopened import, one Yes, an edit and an applied AI result do not ask). Planted: "every unseen version is an edit"; "every edit asks". Host: `cli.ws_mcp_send_rights_live` D (the host's own promotion stays covered; planted: only proposals covered) and E (a branch that can no longer be read after the start is refused with the flag; planted: the earlier rule).
- [ ] T023 W7a: the AI song flow keeps asking as W3 (no proof that nothing of the open song is sent); spec rows W6, W7, W7a.

## Phase 3c: Reader round 3 (2026-12-23)

The planted faults are patches in MidiGenesis-tmp/spec-handover; every log goes to MidiGenesis-tmp/spec6-logs.

- [ ] T025 [US1] Red tests first: the song built from an import, every way of FR-015 (tests/ai/send_rights_check.cpp `planWays`, `mergeWays`, `buildWays`, `workspaceWays`: each prints `origin kept, <way>: yes; own song stays own: yes`), a proposal without its origin (tests/core_standalone/mcp_song_workspace_check.cpp `checkProposalKeepsTheOrigin`), and import, lock, apply a plan in the MGL tab, W2 and W3 ask (tests/gui/test_send_rights_routes.cpp `lockedImportStillAsksAfterAPlan`).
- [ ] T026 [US1] FR-015: `keepImportOrigin` (include/midigenesis/core/provenance_rights.h, src/core/provenance_rights.cpp), called at the places plan.md lists under "Origin kept". Planted: planted-4036-lock-loses-source.patch (T025's plan cases and the window test fail), planted-4036-merge-loses-source.patch (T025's merge case fails), planted-4036-paste-loses-source.patch (its paste case), planted-4036-proposal-loses-source.patch (`checkProposalKeepsTheOrigin`).
- [ ] T027 [US1] FR-002: `importOrigin` gives `unknown` for an empty or unreadable `source` (src/core/provenance_rights.cpp), used by src/ai/consent/send_rights.cpp and src/gui/document.cpp. Test: tests/ai/send_rights_check.cpp `unreadableOriginCase`. Planted: planted-4036-unreadable-origin.patch.
- [ ] T028 [US1] FR-006: the two endings (`YesCovers` in include/midigenesis/ai/send_rights.h, src/ai/consent/send_rights.cpp; src/gui/context_action_dialog.cpp and src/gui/composer_session.cpp use `ThisRun`). Tests, one per way: W1 tests/gui/test_send_rights.cpp; W2 and W3 tests/gui/test_send_rights_routes.cpp; both texts tests/ai/send_rights_check.cpp. Planted: planted-4036-question-ending.patch.
- [ ] T029 [US1] FR-012: the notice line names the songs made from decompiled plans and imported charts (include/midigenesis/ai/privacy_summary.h; tests/ai/privacy/mg2356_notice_check.cpp plants the narrower line); docs/cli/README.md (local critic) and docs/mcp/README.md name the same gap. The line in a window is MG-4336.

## Phase 4: Polish

- [ ] T020 Overlap note and code sha to the lead.

## Dependencies

T001-T004 first; T005-T014 after T001-T002; tests after their code. T025 before T026-T028; T029 on its own.
