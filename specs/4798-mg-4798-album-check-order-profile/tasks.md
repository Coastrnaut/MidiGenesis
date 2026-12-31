# Tasks: MG-4798

**Input**: spec.md, plan.md, research.md, quickstart.md in this folder

**Tests**: required (builder rules 2026-12-25: a test and a plant per acceptance point). A task is ticked only from a build or test log.

## Phase 1: User Story 1 - No chosen order, no order fail (P1)

- [ ] T001 [US1] In include/midigenesis/composer/album.h: Outcome::NotChosen (`not_chosen`), struct ArcCheckOptions { bool countOrderOnlyWhenChosen = false; }, bool orderChosen(const Album&), checkArc(a, readings, ArcCheckOptions = {}) (FR-001, FR-002)
- [ ] T002 [US1] In src/composer/album.cpp: outcomeName, orderChosen, and checkArc giving applicable order-dependent rules NotChosen when the option is set and no order was chosen; only Fail counts (FR-002, FR-003)
- [ ] T003 [US1] In src/cli_ws/ws_cli.cpp (album check, :2224) and src/cli/studio/studio_album_export.cpp cmdAlbumCheck (:1140) pass {true}; export (:1183) and album.cpp:1206 unchanged (FR-002, FR-004)
- [ ] T004 [US1] In tests/core_standalone/album_check.cpp: an album breaking classic rules with no order_profile -> pass, every order rule not_chosen; with order_profile -> fails as today; arc_template rise-v1 counts; a track outside the band fails; default options unchanged (US1 AS1-AS4)
- [ ] T005 [US1] In tests/cli/studio/album_export/album_export_contracts.cmake: `studio album check` on a synthetic album with no chosen order reports order rules not_chosen; the export bundle bytes are unchanged (US1 AS1, AS5)
- [ ] T006 [US1] Plant C:/GIT/MidiGenesis-tmp/w-4780/plants/4798-count-always.patch (option ignored) turns core.album and cli.album_export_contracts red
- [ ] T007 [US1] Shared build (after the lead's yes): build mg_core_tests midigenesis_ws midigenesis_studio_core; run core.album and cli.album_export_contracts clean and with the plant

## Dependencies

- Code tasks before the test task of the same story; the plant after the test; the build after all code and plants.
- No [P] tasks: each story touches one or two files in sequence.

## Implementation Strategy

US1 is the whole MVP.
