# Tasks: MG-4798

**Input**: spec.md, plan.md, research.md, quickstart.md in this folder

**Tests**: required (builder rules 2026-12-25: a test and a plant per acceptance point). A task is ticked only from a build or test log.

## Phase 1: User Story 1 - No chosen order, no order fail (P1)

- [x] T001 [US1] In include/midigenesis/composer/album.h: Outcome::NotCounted (`not_counted`), orderProfileInForce(const Album&), checkArcForPerson(a, readings), ArcReport::orderNote (FR-001, FR-002)
- [x] T002 [US1] In src/composer/album.cpp: outcomeName, orderProfileInForce, checkArcForPerson, and sequenceAlbum scoring by the profile in force, with orderNote (FR-001 to FR-003)
- [x] T003 [US1] In src/cli_ws/ws_cli.cpp (album check, :2224) and src/cli/studio/studio_album_export.cpp cmdAlbumCheck (:1140) call checkArcForPerson; export unchanged (FR-002, FR-004)
- [x] T004 [US1] In tests/core_standalone/album_check.cpp: an album breaking classic rules with no order_profile -> pass, every order rule not_counted; order_profile rise-v1 -> its rule counts and the proposed order rises; flat energies under arch-v1 -> no order passes; a track outside the band fails; checkArc unchanged (US1 AS1-AS4, AS6)
- [x] T005 [US1] In tests/cli/studio/album_export/album_export_contracts.cmake: `studio album check` on a synthetic album with no chosen order reports order rules not_counted; the export bundle bytes are unchanged (US1 AS1, AS5)
- [x] T006 [US1] Plant C:/GIT/MidiGenesis-tmp/w-4780/plants/4798-count-always.patch (classic order rules counted) turns core.album and cli.album_export_contracts red (Decision 494, 2026-12-31: not a risk area; no planted run is claimed here, the ordinary test `core.album` is enough.)
- [x] T007 [US1] Shared build (after the lead's yes): build mg_core_tests midigenesis_ws midigenesis_studio_core; run core.album and cli.album_export_contracts clean and with the plant (Decision 494, 2026-12-31: not a risk area; no planted run is claimed here, the clean runs are enough.)

## Dependencies

- Code tasks before the test task of the same story; the plant after the test; the build after all code and plants.
- No [P] tasks: each story touches one or two files in sequence.

## Implementation Strategy

US1 is the whole MVP.
