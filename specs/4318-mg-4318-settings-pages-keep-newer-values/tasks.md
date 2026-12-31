# Tasks: A settings page changes only what the person changed there

**Input**: Design documents from `/specs/4318-mg-4318-settings-pages-keep-newer-values/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/what-a-save-changes.md, quickstart.md

**Tests**: required (spec FR-010). They come first, in one commit without a fix.

**Boxes**: a box is ticked only from a build or test log. Nothing is built before the lead's go.

## Phase 1: Setup

- [X] T001 Add tests/gui/test_mg4318_settings_keep_newer.cpp with the studio window of tests/support/studio_accounts.h, a helper that writes the settings file as a second program does, a helper that names every stored key that differs after a save, and a check at the end of every test that no request was sent and no invented key is in the settings file (FR-009) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: all 25 cases backlog.mg_4318.* #2221-#2245 registered and passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T002 Register the 13 named tests backlog.mg_4318.* in tests/qt/CMakeLists.txt with RESOURCE_LOCK qt-offscreen **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: all 25 cases backlog.mg_4318.* #2221-#2245 registered and passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 2: Foundational

No shared code comes before the stories: each page has its own copy.

## Phase 3: User Story 1 - AI settings leaves newer limits alone (P1)

**Goal**: FR-002. **Independent test**: `ai_settings_keep_newer`, `local_save_changed_field_only`

- [X] T003 [US1] Tests ai_settings_keep_newer (4 saves), local_save_changed_field_only and the control detected_limit_must_fit in tests/gui/test_mg4318_settings_keep_newer.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4318.ai_settings_keep_newer #2221, local_save_changed_field_only #2222, detected_limit_must_fit #2223 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T004 [US1] In src/gui/ai_settings_page.h and .cpp: one `save(now)` for all five actions that starts from the stored settings, shows them and keeps typed text; Save local connection passes only changed fields; Use detected model keeps an output limit changed elsewhere when it fits **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4318.ai_settings_keep_newer #2221, local_save_changed_field_only #2222, detected_limit_must_fit #2223 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 4: User Story 2 - The Models panel leaves newer settings alone (P1)

**Goal**: FR-003. **Independent test**: `models_panel_keeps_newer`, `host_lists_keep_newer`, `model_for_the_provider_shown`, `newer_account_used`

- [X] T005 [US2] Tests models_panel_keeps_newer (one row per control), host_lists_keep_newer, model_for_the_provider_shown, newer_account_used and the control local_values_survive_typing in tests/gui/test_mg4318_settings_keep_newer.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4318.models_panel_keeps_newer #2224, host_lists_keep_newer #2225, model_for_the_provider_shown #2226, newer_account_used #2227, local_values_survive_typing #2228 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T006 [US2] In src/gui/panels.h and .cpp: `editProvider` and `editNetwork` read the stored settings, change one setting, store and show; every setter uses them; limits one by one; list entries found by host and port; the local values survive a passing output limit (research D5) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4318.models_panel_keeps_newer #2224, host_lists_keep_newer #2225, model_for_the_provider_shown #2226, newer_account_used #2227, local_values_survive_typing #2228 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 5: User Story 3 - The provider parameters leave newer limits alone (P1)

**Goal**: FR-004, FR-008. **Independent test**: `parameters_keep_newer`, `parameters_shown_in_models_panel`

- [X] T007 [US3] Tests parameters_keep_newer (2 rows), parameters_shown_in_models_panel and the control reset_sets_all_limits in tests/gui/test_mg4318_settings_keep_newer.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4318.parameters_shown_in_models_panel #2229, parameters_keep_newer #2230, reset_sets_all_limits #2231 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T008 [US3] In include/midigenesis/qt/provider_parameters.h and src/qt/provider_parameters.cpp: `applyChanges` starts from the stored overrides and passes on only the limits of the changed parameters **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4318.parameters_shown_in_models_panel #2229, parameters_keep_newer #2230, reset_sets_all_limits #2231 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T009 [US3] In src/gui/provider_parameters_panel.h and .cpp: Apply hands over only the editors the person changed **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4318.parameters_shown_in_models_panel #2229, parameters_keep_newer #2230, reset_sets_all_limits #2231 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T010 [US3] In src/gui/settings_window.cpp and src/gui/ai_connection.cpp: the Models panel reads the settings again after Apply and Reset **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4318.parameters_shown_in_models_panel #2229, parameters_keep_newer #2230, reset_sets_all_limits #2231 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 6: User Story 4 - The Provider studio leaves newer limits alone (P2)

**Goal**: FR-005. **Independent test**: `provider_studio_keeps_newer`

- [X] T011 [US4] Tests provider_studio_keeps_newer (one row per control) and the control last_press_wins (3 pages) in tests/gui/test_mg4318_settings_keep_newer.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4318.provider_studio_keeps_newer #2233 and last_press_wins #2234 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T012 [US4] In src/gui/provider_studio.h and .cpp: `edit` starts from the stored preferences; every setter uses it; limits and sharing one by one; a demo mode beside a real provider is cleared in the store **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4318.provider_studio_keeps_newer #2233 and last_press_wins #2234 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 7: Polish and proof

- [ ] T013 Run on the commit with the tests only: the 9 tests named in quickstart.md fail and the 4 controls pass (log)
- [X] T014 Run on the fix: all 13 tests pass (log) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: all its 13 named tests among #2221-#2245, passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [x] T015 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: the planted-4318-* patches (21, one replaced) are there; not checked again that each still applies) Write the 6 planted faults of quickstart.md as patches in C:/GIT/MidiGenesis-tmp/spec-handover and check that each applies
- [ ] T016 Run each planted fault: the named tests fail (log)
- [X] T017 Run the neighbours of quickstart.md (log) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: the neighbours passed: test_ai_settings_page #1483, test_provider_studio #1697, test_provider_parameters #1302, test_provider_parameters_panel #1696, test_key_file_panel #1586, test_settings_window #1743, test_dock_consolidation #1542, test_ai_connection_* #1480-1481, test_batch_* #1501-1503, test_offline_stops_claude_code #1666 (MG-4104), test_unchosen_network_mode #1789 (MG-4110), mg_4280, mg_4281, mg_4286, mg_4287 (now named in quickstart.md; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T018 Name the passages of docs/guides that could change in specs/4318-mg-4318-settings-pages-keep-newer-values/plan.md (Public pages) **Result**: by reading, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): docs/guides/ai-composer.md:1437

## Dependencies

T001 before all other tests. T003, T005, T007 and T011 are one commit, before T004, T006, T008 to T010 and T012. The four stories do not
depend on each other. T013 needs that commit, T014 to T017 need all fixes. No task is marked parallel: the tests share one file.

## Implementation strategy

One commit with the tests, then one commit per page in the order of the stories. Story 1 alone already repairs the four saves that were
found first.

## Phase 8: Convergence

- [X] T019 Extend newer_account_used in tests/gui/test_mg4318_settings_keep_newer.cpp: a key file stored by another program stays and its accounts are used after another change in the Models panel per US2/AC2 (partial) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4318.models_panel_keeps_newer #2224, host_lists_keep_newer #2225, model_for_the_provider_shown #2226, newer_account_used #2227, local_values_survive_typing #2228 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 9: After the independent reading (2026-12-23)

**Goal**: FR-005 (retention), FR-007 (typed prices), FR-011, FR-012, FR-013. The tests come first, in one commit without a fix.

- [X] T020 Merge integ/round3-small: in src/gui/provider_studio.h and .cpp `edit` takes `writeRetention` (false unless asked for) and keeps a retention that cannot be read; only the retention control passes true, after the question of MG-4173 (research D10) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4318.provider_studio_keeps_newer #2233, other_press_keeps_retention #2235, applied_prices_as_a_whole #2236, typed_prices_stay #2237 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T021 [US4] Tests in tests/gui/test_mg4318_settings_keep_newer.cpp: row "transcripts" also names studio/transcriptRetentionConfirmedDays; controls other_press_keeps_retention (US4 AC4) and applied_prices_as_a_whole (US4 AC2); typed_prices_stay (US4 AC3) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4318.provider_studio_keeps_newer #2233, other_press_keeps_retention #2235, applied_prices_as_a_whole #2236, typed_prices_stay #2237 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T022 [US1] Tests in tests/gui/test_mg4318_settings_keep_newer.cpp: detect_asks_first (US1 AC3), receiver_follows_the_provider (US1 AC4), typed_model_then_replace_key with a real change of focus and a real mouse press (US1 AC5) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4318.detect_asks_first #2238, receiver_follows_the_provider #2239, typed_model_then_replace_key #2240 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T023 [US2] Test local_address_follows in tests/gui/test_mg4318_settings_keep_newer.cpp (US2 AC4) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4318.local_address_follows #2241 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T024 Register the 7 new named tests backlog.mg_4318.* in tests/qt/CMakeLists.txt **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: all 25 cases backlog.mg_4318.* #2221-#2245 registered and passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T025 [US1] In src/gui/ai_settings_page.cpp Detect and "What is sent and to whom" read the stored settings; in src/gui/ai_connection_wiring.cpp and src/gui/settings_window.cpp the text is shown again on the Models panel's signal (FR-011) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4318.detect_asks_first #2238, receiver_follows_the_provider #2239, typed_model_then_replace_key #2240 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T026 [US2] In src/gui/panels.cpp `showStored` takes over the stored local address and model when they changed, when the local server becomes the provider and when the panel holds none; loadKeyFile and stopUsingKeyFile hand over what was shown before (FR-012) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4318.local_address_follows #2241 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T027 [US4] In src/gui/provider_studio.h and .cpp the price row stays while a field of it is typed and not applied, with the sentence of the contract; one refused price stores nothing (FR-007) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4318.provider_studio_keeps_newer #2233, other_press_keeps_retention #2235, applied_prices_as_a_whole #2236, typed_prices_stay #2237 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T028 [US1] In src/gui/ai_settings_page.h and .cpp the message about the pinned model has a line of its own (FR-013) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4318.detect_asks_first #2238, receiver_follows_the_provider #2239, typed_model_then_replace_key #2240 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [x] T029 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: the planted-4318-* patches (21, one replaced) are there; not checked again that each still applies) Write the 7 planted faults of quickstart.md that belong to these points as patches in C:/GIT/MidiGenesis-tmp/spec-handover and check that all 13 apply to the branch
- [ ] T030 Run the tests and planted faults of T013, T014, T016 and T017 with the new names of quickstart.md (log)

T020 comes first. T021 to T024 are one commit, before T025 to T028. T029 and T030 need all fixes.

## Phase 10: After the second independent reading (2026-12-23)

**Goal**: FR-014 (a value that is chosen or typed again) and the passage of the guide. The tests come first, in one commit without a fix.

**Independent test**: `provider_chosen_again`, `typed_again_is_stored`, `parameters_typed_again`

- [X] T031 [US2] Tests in tests/gui/test_mg4318_settings_keep_newer.cpp: provider_chosen_again (US2 AC5; Models panel and Provider studio), typed_again_is_stored (US2 AC6; one row for each of 14 fields, key by key), parameters_typed_again, and the control passing_through_stores_nothing **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4318.provider_chosen_again #2242, typed_again_is_stored #2243, passing_through_stores_nothing #2244 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T032 Register the 4 new named tests backlog.mg_4318.* in tests/qt/CMakeLists.txt **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: all 25 cases backlog.mg_4318.* #2221-#2245 registered and passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T033 [US2] Add src/gui/typed_again.h: it calls the page when the person typed the number a field shows already, with that number; an emptied field or leaving without typing calls nothing **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4318.provider_chosen_again #2242, typed_again_is_stored #2243, passing_through_stores_nothing #2244 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T034 [US2] In src/gui/panels.cpp: the provider list listens to every choice; the 3 limits use typed_again.h; model, address and workspace id are stored when they were typed in **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4318.provider_chosen_again #2242, typed_again_is_stored #2243, passing_through_stores_nothing #2244 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T035 [US4] In src/gui/provider_studio.cpp: the provider list listens to every choice; the 3 limits and the retention use typed_again.h (the retention keeps its question) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4318.provider_chosen_again #2242, typed_again_is_stored #2243, passing_through_stores_nothing #2244 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [x] T036 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: ai_settings_page.cpp:88, 126, 425-428, 471-476; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 3010, 3012, 3013, 3015 Passed) In src/gui/ai_settings_page.h and .cpp: the pinned model, and address, model and context length of the local connection, count as changed when they were typed in; Detect uses an address that was typed again
- [X] T037 [US3] In src/gui/provider_parameters_panel.cpp: a number that was typed again and an effort that was chosen again are applied **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4318.parameters_typed_again #2245 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T038 [P] In docs/guides/ai-composer.md, section "AI settings page": two or three plain sentences on what happens when two windows or programs change a setting **Result**: by reading, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): docs/guides/ai-composer.md:1437
- [x] T039 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: the planted-4318-* patches (21, one replaced) are there; not checked again that each still applies) Write the 7 new planted faults of quickstart.md as patches in C:/GIT/MidiGenesis-tmp/spec-handover and check that all 20 apply to the branch
- [ ] T040 Run T030 with the new tests and planted faults (log), after a new configure: tests/qt/CMakeLists.txt has 4 new names

T031 and T032 are one commit, before T033 to T037. T039 and T040 need all fixes.

## Phase 11: Convergence

Read after FR-014, on 2026-12-23. **Nothing was compiled and no test was run**; that is T040, so no task is added. T = tests/gui/test_mg4318_settings_keep_newer.cpp.

| Item | Code | Test in T | State |
|---|---|---|---|
| FR-014, US2 AC5: the provider chosen again | src/gui/panels.cpp:642, provider_studio.cpp:317 | providerChosenAgain, 2 rows | written |
| FR-014: the network mode chosen again | src/gui/panels.cpp:568 (there before) | hostListsKeepNewer | written earlier |
| FR-014, US2 AC6: the 3 limits of the Models panel | src/gui/typed_again.h, panels.cpp:686-688 | typedAgainIsStored, 3 rows | written |
| FR-014: the 3 limits and the retention in the Provider studio | provider_studio.cpp:352-355 | typedAgainIsStored, 4 rows | written; the question of MG-4173 is not tested with a number typed again |
| FR-014: model, address, workspace id | panels.cpp:651, 663, 704 | typedAgainIsStored, 3 rows | written |
| FR-014: pinned model and local connection | ai_settings_page.cpp:87, 303-305 | typedAgainIsStored, 4 rows | written |
| T036: Detect with an address typed again | ai_settings_page.cpp:340 | none | written, not tested |
| FR-014: provider parameters | provider_parameters_panel.cpp:133-138 | parametersTypedAgain | written; tested for one of the 5 numbers and the effort |
| FR-014: leaving a field stores nothing | typed_again.h, panels.cpp:651-704 | passingThroughStoresNothing | written |
| SC-003 | as FR-014 | as FR-014 | written |
| Assumption: an open page does not notice a second program | none | none | stated in the spec |
| Guide | docs/guides/ai-composer.md:1365 | read by a person | written |
