# Tasks: Weight profile and kit keymap chosen by song genre (MG-3688)

## Phase 1: Setup

- [x] T001 Add resources/factory/genre-selection.json (mg.genre_selection/1, version genre-selection/1; funk keymap null, industrial keymap kit.keymap.industrial-full5, weights_version funk-v1 / industrial-v1), its MANIFEST row factory.genre.selection (kind factory.genre, embed mg_core) and the kind in cmake/MidiGenesisResources.cmake

## Phase 2: Foundational

- [x] T002 Core selection in include/midigenesis/analysis/genre_selection.h and src/analysis/genre_selection.cpp: genreSelection(genre) -> record or genre.unknown / genre.no_keymap / genre.table
- [x] T003 Add tests/fixtures/genre/selection-expected.json (the parity oracle)

## Phase 3: US1+US2 - Acceptance by genre (P1)

- [x] T004 [US1] accept.py: --genre (single and --batch), select_genre() reading the MANIFEST-checked table, contract weights/dialect check, keymap from the table, verdict["selection"]; conflicts with --keymap/--keymap-profile are usage errors, in scripts/experiments/review/accept.py
- [x] T005 [US1] accept_test.py cases: industrial selection equals the expected file; funk refused; weights mismatch error; flag conflict; one --batch case carrying selection, in scripts/experiments/review/tests/accept_test.py

## Phase 4: US3 - Factory post by genre (P1)

- [x] T006 [US3] PostOptions.genreKeymap and --genre-keymap (include/midigenesis/orchestration/factory_post.h, src/orchestration/factory_post.cpp, src/cli/factory_post_cli.cpp): keymap from the table, record["selection"], factory.genre_no_keymap, factory.usage with --keymap
- [x] T007 [US3] factory post CLI case for --genre-keymap (industrial records selection; funk refused) in the existing factory post test

## Phase 5: US4 - Parity (P2)

- [x] T008 [US4] Core test tests/analysis/genre_selection_check.cpp: both genres against selection-expected.json, unknown genre, table/version consistency

## Phase 6: Polish

- [X] T009 Docs/help text, catalogs/goldens if changed; targeted tests and agent-ninja-product; commit. Evidence: the batch gate at 08098016e, run 20261218T135429Z (`.autonomy/evidence/MG-3696/20261218T135429Z/manifest.json`, `test-product.log` beside it): configure, build-release and test-product, 2394 of 2394 passed with no flaky reruns, including `analysis.genre_selection_parity` and `cli.factory_post`.

## Dependencies

T001 -> T002 -> T004..T008. T003 before T005 and T008.

## Phase 7: Convergence

- [x] T010 Document `factory post --genre-keymap` and the selection record in docs/cli/README.md per FR-006 (partial)
