# Tasks: Realising a score to MIDI never contacts a provider (MG-1294)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/realise-offline-check.md

**Test regex (targeted run)**: `^(backlog\.cap_0008\.ac01_realise_score_offline_without_provid|cli\.r6_studio_song|governance\.(interface_index|r6_test_honesty))$`

No product source changes. All work is in the new check, its registration and the honesty entry.

## Phase 1: Setup

- [ ] T001 Write RESUME.md (stage, open tasks) in specs/1294-mg-1294-privacy-provider-exported-midi-or-package-musician-create/RESUME.md

## Phase 2: Foundational

- [x] T002 Create tests/cli/studio/export/realise_offline_check.cpp with `main(argc, argv)` taking `<repo-root> <work-dir>` (QCoreApplication for the stand-in's event loop), the egress sampler (`mg::qt::transportCounters()` attempts/hostLookups/networkObjects plus `MockHttpServer::connections` from tests/support/mock_http_server.h; delta = after - before, "every delta 0"), and the playable reader (`midi::readSmf` from include/midigenesis/midi/smf.h ok, a track with a note-on, every track ends with end-of-track, note-on count == envelope `result.notes` when `result.output.overlap_rewrites` is 0, else >= `notes - overlap_rewrites`)
- [x] T003 In the same file, the planted host: a copy of `mg::wscli::studioHost()` (src/cli_ws/studio_host.h) with `keyRing` replaced by an in-memory vault holding `sk-ant-test-fake-1294` (the `hostDouble` pattern of tests/cli/studio/keys/keys_cli_check.cpp); `ws::kConsentStoreEnv` set to `<work>/consent-store.json` before any consent call; a cloud grant written through `mg::qt::ConsentStore` and a mock grant via `studio consent record --project <dir> --scope mock --i-agree`; the project made from tests/fixtures/r6/main/songs/main-01.mgl with `openWorkspaceDirectory` + `readLegacy` + `importLegacy` (the `makeProject` pattern of tests/cli/studio/song/song_cli_check.cpp). Nothing touches the real key store or consent store (FR-009)
- [x] T004 Register in tests/cli/CMakeLists.txt inside the `if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws AND TARGET mg_ws_cli)` block: `mg_test_program(mg_qt_tests realise_offline_check cli/studio/export/realise_offline_check.cpp)`, link `mg_core mg_ws_cli Qt6::Core Qt6::Network`, `mg_apply_flags`, `add_test(NAME backlog.cap_0008.ac01_realise_score_offline_without_provid COMMAND mg_qt_tests realise_offline_check "${PROJECT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/realise_offline")` with `PASS_REGULAR_EXPRESSION "realise_offline_check: OK" RUN_SERIAL TRUE TIMEOUT 300 ENVIRONMENT "${_mg_script_env};MG_NO_LIVE_CALLS=1"`; re-run `cmake --preset windows-msvc-ninja`

## Phase 3: User Story 1 - realise with a provider set up, nothing sent (P1)

**Independent test**: modes `ac01_mgl`, `ac01_project`, `ac01_offline`

- [x] T005 [US1] Mode `ac01_mgl` in tests/cli/studio/export/realise_offline_check.cpp: with the stand-in listening, sample, run `studio snapshot --input main-01.mgl --out <work>/ac01_mgl/song.mid --json` through `mg::studio::run` with the planted host, sample; expect exit 0, playable, all deltas 0; run again to `song2.mid` and require byte-identical files (SC-003)
- [x] T006 [US1] Mode `ac01_project` in the same file: `studio snapshot --project <dir> --out <work>/ac01_project/song.mid --json`; same expectations
- [x] T007 [US1] Mode `ac01_offline` in the same file: no key, no grants (fresh consent store path), same expectations
- [x] T008 [US1] Print one contract line per mode (`<mode> exit= playable= notes= attempts= lookups= objects= connections= verdict=`) and scan every captured stdout/stderr and every file in the work dir for `sk-ant-test-fake-1294`; any hit fails (FR-006)

## Phase 4: User Story 2 - a realise route that sends is caught (P1)

**Independent test**: modes `plant_send`, `plant_refused`

- [x] T009 [US2] Mode `plant_send` in tests/cli/studio/export/realise_offline_check.cpp: the planted realise route runs the same `studio snapshot` command and then, inside the measured window, one `mg::qt::guardedPostJson` (include/midigenesis/qt/llm.h) POST to the stand-in's `http://127.0.0.1:<port>/v1/messages` on a background thread (the transport refuses the UI thread, `net.ui_thread`); expect the file playable and the verdict `fail: attempts, connections`
- [x] T010 [US2] Mode `plant_refused` in the same file: the planted route's one `guardedPostJson` goes to `https://203.0.113.1/v1/messages` with offline network settings, refused before any connection; expect verdict `fail: attempts` (and connections 0)
- [x] T011 [US2] Overall verdict (print the total duration in ms; SC-004 under 120000 ms is reported, not asserted, as this host is not a reference host): print `realise_offline_check: OK` only when the three `ac01_*` modes pass and both `plant_*` modes produce the expected failure; otherwise `realise_offline_check: FAIL <n>` with one `FAIL <reason>` line each

## Phase 5: Polish & Cross-Cutting

- [ ] T012 Add a reviewed entry (id `realise-offline-mg1294`, programs `realise_offline_check`, reason: in-process studio snapshot with a counted egress probe and two planted sends that must fail) to tests/r6/end_user_paths/honesty-reasons.json; check with `ctest -C Release --show-only=json-v1 > <tmp>/ctest.json` then `mg_repo_check test-honesty --root <slot> --ctest-json <tmp>/ctest.json` ("test honesty: OK")
- [x] T013 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: governance.interface_index no. 877 Passed) Confirm no new schema literal, CLI command, MCP tool or studio action was added, so tests/resources/generated/reference/interfaces/interface-index.json is unchanged; run the interface index in `-DMODE=check` ("0 defects")
- [x] T014 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.cap_0008.ac01 no. 4250 Passed; note: that report stands in place of RESUME.md) Build `realise_offline_check` through the build token and run the targeted regex above through the test token; record pass/fail per test in RESUME.md
- [x] T015 (planted send inside the test, tests' realise_offline_check.cpp:309-322, passed in gate 43 (20270102T033636Z)) Planted-failure proof: temporarily expect `plant_send` to pass and confirm the program prints `realise_offline_check: FAIL`; revert

## Dependencies

T002 → T003 → T004 → (T005..T008) → (T009..T011) → T012..T015. All tasks edit the same test file, so no [P] tasks.

## Implementation strategy

MVP is Phase 3 (US1 modes); Phase 4 makes the check trustworthy and is required before the gate.
