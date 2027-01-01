# Tasks: Adding a song to an album keeps the planned key, tempo and energy (MG-4154)

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d (C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4), tests no. 62, 812 to 829, 3314, 3315, 4387, 4388, 4390, 4406 and 4469 Passed. "night B4" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-nightB4.md, block 3 (kept as reads-nightB4-fixed-1230b.md, sha256 b6de9111fb), read at cd0451833d. Ticked by hand from that report on 2026-12-30.

**Input**: specs/4154-mg-4154-album-keeps-planned-values/ (spec, plan, research, data-model, contracts, quickstart)
**Tests**: requested (each AC has a user-path test with its planted fault). Tests and code first; no build until the
batch gate's `gate.lock` is gone; then one build of own targets through the token.

## Phase 1: Setup

- [X] T001 Create tests/cli/studio/album_planned/ with a header comment naming modes cases | old | help | together and the fixture argument (tests/fixtures/album_stage/planted) in tests/cli/studio/album_planned/album_planned_check.cpp

## Phase 2: Foundational (album model)

- [X] T002 Add `struct SongValues {std::string key; int tempo = 120; double energy = 0.5; std::string revision;}` and `std::optional<SongValues> song` to album::Track in include/midigenesis/composer/album.h (comment: MG-4154, written only when known)
- [X] T003 Write `song` in albumToJson only when set, read it in albumFromJson (add "song" to the onlyKeys list), in src/composer/album.cpp
- [X] T004 In validateAlbum refuse `song` on a track without branch (ws.album.track) and check "an album key (parseAlbumKey)", "20..300", "0..1", revision non-empty, in src/composer/album.cpp
- [X] T005 Add `struct PlanEntry` and `PlanEntry planEntry(const Track&)` plus `Json planEntryToJson(const PlanEntry&)` (planned or "unknown", song, song_version, differs from key/tempo only, sameKey rule) in include/midigenesis/composer/album.h and src/composer/album.cpp

## Phase 3: User Story 1 - See that a song missed its plan (P1)

**Independent test**: cli.studio.album_planned_cases

- [X] T006 [US1] Test mode `cases`: for each of the 14 cases of cases.json create the album from album.json, add each song with id = file stem before the first "-", collect `plan.differs` per track; expect FX-A2-F → two:[tempo], FX-A3-F → two:[key], others none; album keeps planned values; planted: an album JSON copy with the plan overwritten and no `song` field is rejected by the same defects check, in tests/cli/studio/album_planned/album_planned_check.cpp
- [X] T007 [US1] AlbumService::addTrack keeps planned key/tempo/energy of a planned slot and stores `song` {values of the incoming track, revision of the new song version}; the revision is the RevisionId handed to `req.alsoInTransaction`, so `song` is set inside that callback before writeAlbumRevision (validateAlbum runs before with `song` unset); a new slot gets planned = song values and `song`; update the addTrack comment, in src/workspace/album_store.cpp and include/midigenesis/workspace/album_store.h
- [X] T008 [US1] cmdAlbumAddTrack adds `"plan": planEntryToJson(planEntry(track))` for the added track to its result, in src/cli/studio/studio_album_export.cpp

## Phase 4: User Story 2 - Albums stored before still open (P1)

**Independent test**: cli.studio.album_planned_old_album

- [X] T009 [US2] Test mode `old`: an album JSON in today's form with a filled track (branch, no `song`) round-trips byte for byte and keeps its albumHash; planEntry gives planned "unknown", song values = stored, song_version "unknown"; a planned track without branch gives its planned values; planted: an entry claiming planned values for the old filled track is rejected, in tests/cli/studio/album_planned/album_planned_check.cpp

## Phase 5: User Story 3 - Help on the real key (P2)

**Independent test**: cli.studio.album_planned_help

- [X] T010 [US3] Add "A song's real key is the KEY line of the song (its declared key), not a key read from its notes." to the details of `album stage` in src/cli/studio/studio_album_stage.cpp
- [X] T011 [US3] Test mode `help`: `studio album stage --help` contains the sentence; planted: the help text with the sentence removed is rejected, in tests/cli/studio/album_planned/album_planned_check.cpp

## Phase 6: User Story 4 - Plan, song version and song value together (P2)

**Independent test**: cli.studio.album_planned_together

- [X] T012 [US4] cmdAlbumStage adds `"plan"` (album order) with planEntry per track plus `current_version` from exportInputs; text output prints one `plan <id>: planned ... | song ... (rev) | differs: ...` line; record unchanged, in src/cli/studio/studio_album_stage.cpp
- [X] T013 [US4] Test mode `together`: album with FX-A2-F songs; `studio album stage --json` has `plan` entries with planned, song, song_version equal to the add-track song_revision and current_version; the `record` member equals stageRecordText(buildStageRecord+addStageFacts) of the same album read back in the test (record unchanged by the `plan` list); add-track result has the same entry; planted: an entry without song_version is rejected, in tests/cli/studio/album_planned/album_planned_check.cpp

## Phase 7: Polish

- [X] T014 Register `album_planned_check` in mg_core_tests (sources tests/cli/studio/album_planned, link mg_studio_cli mg_core) and four tests cli.studio.album_planned_{cases,old_album,help,together} with the fixture dir, in tests/core/CMakeLists.txt
- [X] T015 (independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-494-c.md, sha256 5179fc3407; gate 38, run 20261231T112840Z, no. 63, 825 to 828, 3330, 4408, 4409 and 4490 Passed) After gate.lock is gone: one build `--target mg_core_tests mg_studio_cli` through the build token (-j 5), regenerate the catalog pages (`mg_core_tests r6_studio_catalog_check docs tests/resources/generated/reference/cli/command-catalog.md --write` and `cli_reference .../cli-reference.md --write`; the add-track and stage output schemas and the stage help changed), then `ctest -R "album|catalog"` through the test pool; record results in specs/4154-mg-4154-album-keeps-planned-values/quickstart.md

## Dependencies

T001 → T002..T005 → (US1 T006-T008) → US2 T009 → US3 T010-T011 → US4 T012-T013 → T014 → T015. US3 is independent of
US1/US2 (help text only). Parallel: T010 with T007; T009 with T008 (different files).

## Implementation strategy

MVP = US1 (the overwrite fault). US2 guards stored albums, US3-US4 are the shown text.

## Phase 8: Convergence

- [x] T016 (gate 32: no. 4469; night B4) Rerun `core.r6_studio_catalog_schema` on the second shared build: the album stage output field `plan` had no `items` (failed on q-try-9ad061f557, fixed in d6d2b6a826, not yet compiled) per FR-006 (partial)

## Phase 9: Research reading b (2026-12-22, round2-read-b.md)

- [X] T017 `studio auto album` keeps the song's own values and version beside the plan (album::songValuesOf at the branch head), in src/composer/autonomous_album.cpp; written, not yet compiled
- [X] T018 The album panel list and `midigenesis_ws album show` give the song's values and name a difference from the plan (album::trackValuesText over AlbumService::planEntries: an older album reads its song, else "planned"); `midigenesis_ws album add-track` and the panel's message name the plan entry, in src/gui/album_panel.cpp and src/cli_ws/ws_cli.cpp; written, not yet compiled
- [X] T019 Tests: gui.album_panel.song_values (tests/gui/test_album_panel.cpp, registered in tests/qt/CMakeLists.txt) and the album stage check in cli.auto_album_saves_album, each with the display from before as planted fault; written, not yet run
- [x] T020 (gate 32: no. 3314, 3315, 4387 and 817 to 820 Passed; night B4) Run `^gui\.album_panel\.|^cli\.auto_album_saves_album$|^cli\.studio\.album_planned_` on the next shared build and record the results

## Phase 10: Research reading 2 (2026-12-22, round2-read-research.md, last section)

- [X] T021 album::albumCannotHold; `studio auto album` leaves such song values out and names the track once (AlbumStored.notes, album.notes, a warning); planEntryWith and `album stage` read that track's song values from the song with the stored values as its plan, in src/composer/album.cpp, src/composer/autonomous_album.cpp, src/cli/studio/studio_auto.cpp and src/cli/studio/studio_album_stage.cpp; written, not yet compiled
- [X] T022 measuredReadings without a plan's KEY: the score's declared key, then the song key, then the track's key, marked key_source planned when a plan is there, in src/composer/album.cpp; written, not yet compiled
- [X] T023 Test cli.album_song_values_hold (tests/cli/studio/auto_album/album_song_values_hold.cmake, registered in tests/cli/CMakeLists.txt) with the planted faults the unchecked values and the planned key as measured; written, not yet run
- [x] T024 (gate 32: no. 62, 812 to 829, 4387, 4388, 4390 and 4406 Passed; night B4) Run `^cli\.album_song_values_hold$|^cli\.auto_album_|^album\.stage_contract$|cli\.studio\.album_` on the next shared build and record the results

## Phase 11: Research third reading (2026-12-23, round2-read-research.md, last section)

- [x] T025 (gate 32; night B4) `studio album stage` uses AlbumService::planEntries' entry whenever its plan is set; a song that declares no key (or cannot be read) gets song_note and its line says so, in src/cli/studio/studio_album_stage.cpp, src/workspace/album_store.cpp and src/composer/album.cpp; written, not yet compiled
- [x] T026 (gate 32: no. 4388; night B4) Case 1b of cli.album_song_values_hold (a song text without KEY, chords Em | Am | B | Em, through album order and album stage; planted fault: today's stage entry): written; open until its log passes on the next shared build
