# Tasks: The album stage record names each song's version and the bible it was made under (MG-4117)

**Input**: specs/4117-mg-4117-album-stage-names-versions/ (spec, plan, research, data-model, contracts, quickstart)
**Tests**: requested (each AC has a user-path test with its planted fault). Code and tests first; no build until the
batch gate's `gate.lock` is gone; one build for the branch (shared with MG-4154).

## Phase 1: Setup

- [X] T001 Create tests/cli/studio/album_versions/album_versions_check.cpp with a header naming modes bible | versions | check | old

## Phase 2: Foundational (record version 3 in mg_core)

- [X] T002 In include/midigenesis/composer/album_stage.h add `kAlbumStageSchema3 = "mg.album.stage/3"`, `std::optional<std::string> songVersion` on SongReceipt (v3, "only when realised"), `std::string albumHead` on StageRecord, `struct SongSource {std::optional<std::string> version; std::optional<std::string> bibleSha256;}` (absent bible = unknown), `songSources(history, album, measuredVersions)` and `Status addStageVersions(StageRecord&, const std::vector<SongSource>&, std::string albumHead)`
- [X] T003 In src/composer/album_stage.cpp write version 3: schema, `album_head`, `songs_read` = "newest version of each song", per realised receipt `song_version` and `bible_sha256` = source bible or "unknown"; a missing song keeps the record's bible; v1 and v2 output unchanged
- [X] T004 In src/composer/album_stage.cpp read version 3: `album_head` and `songs_read` strings, realised receipts need a `song_version` string, `bible_sha256` is the record's, 64 hex or "unknown"; the other_bible rule stays for v1 and v2 only; add the v3 fields to stageRecordFields()
- [X] T005 In src/composer/album_stage.cpp implement songSources: per track the measured version (absent without song); bible = bibleSha256 of the first history revision whose same-id track has `song.revision == version`, else absent

## Phase 3: User Story 1 - The receipt names the bible (P1)

**Independent test**: cli.studio.album_versions_bible

- [X] T006 [US1] Test mode `bible`: add one under bible B1, change the bible (commit an album with another tempo band) to B2, add two, edit one's branch for a third run; check receipts (one: B1, two: B2; after the edit one: unknown); the record reads back; planted: the record re-signed with today's bible in every receipt fails the test's check, in tests/cli/studio/album_versions/album_versions_check.cpp
- [X] T007 [US1] cmdAlbumStage builds the v3 record: history via AlbumService::history(), measured versions from exportInputs, songSources, addStageVersions with the head token, in src/cli/studio/studio_album_stage.cpp

## Phase 4: User Story 2 - The receipt names the song version (P1)

**Independent test**: cli.studio.album_versions_versions

- [X] T008 [US2] Test mode `versions`: every realised receipt's song_version equals the branch head; after an edit of one song exactly one song_version changes; `--album OLDER` gives album_head = head token, songs_read and the answer's songs_note; planted: a receipt without song_version and an older record without album_head are rejected by the check, in tests/cli/studio/album_versions/album_versions_check.cpp
- [X] T009 [US2] Add `songs_note` "the songs are today's newest versions, not those of album revision TOKEN" when the chosen revision is not the head, in src/cli/studio/studio_album_stage.cpp

## Phase 5: User Story 3 - --check FILE (P2)

**Independent test**: cli.studio.album_versions_check

- [X] T010 [US3] Test mode `check`: write with --out, `--check` good → exit 0 outcome readable schema mg.album.stage/3; cut by one character → exit 5 album_stage.truncated; one value changed → exit 5 album_stage.digest_mismatch; `--check` with `--project` → exit 2; `--check` opens no project; planted: a check function that only parses JSON accepts the cut-and-reclosed file and is rejected, in tests/cli/studio/album_versions/album_versions_check.cpp
- [X] T011 [US3] `--check FILE`: param `check` in the catalog; songOptional row, needsPersistentStore off; without check and without --project refuse studio.host.no_persistent_store; check with project/album/out refuse studio.usage.album_stage_check; read the file (studio.io.read on failure), readStageRecord, answer {outcome readable, schema, songs, album_revision}, in src/cli/studio/studio_album_stage.cpp
- [X] T012 [US3] Map `album_stage.*` codes to exit 5 (validation) in exitCodeFor, in src/cli/studio/studio_core.cpp

## Phase 6: User Story 4 - Old records stay readable (P2)

**Independent test**: cli.studio.album_versions_old

- [X] T013 [US4] Test mode `old`: build v1 (buildStageRecord) and v2 (addStageFacts) records of a synthetic album, write them, `--check` each → readable with schema /1 and /2; planted: the v1 text re-labelled mg.album.stage/2 and re-signed is refused (lacks title), in tests/cli/studio/album_versions/album_versions_check.cpp

## Phase 7: Polish

- [X] T014 Register album_versions_check (mg_core_tests, link mg_studio_cli mg_core) and cli.studio.album_versions_{bible,versions,check,old} in tests/core/CMakeLists.txt
- [X] T015 (2026-12-24: the help text is at studio_album_stage.cpp:146; the catalog renewed in e3f1de2194 and governance.r6_studio_catalog_docs passed, test-lists-2.log) Update the help text of album stage (v3 fields and the sentence on song_version and bible_sha256) in src/cli/studio/studio_album_stage.cpp; regenerate the catalog pages with the MG-4154 T015 build
- [X] T016 Update MG-3823's test to the new version, in tests/cli/studio/reports/album_stage_command_check.cpp: the written record is version 3 (line 119 `read->version == 2`), and fullRecord() also gets addStageVersions so help and record agree field by field (helpDefect)
- [X] T017 (2026-12-24, results in quickstart.md; evidence.r8_kit_ops_catalog not run here: its program is not built in the slot) After gate.lock is gone (also regenerate tests/resources/generated/reference/interfaces/interface-index.json with `cmake -DMODE=write -P tests/governance/interface_index/interface_index.cmake`): the shared build (MG-4154 T015), then `ctest -R "album_versions|album_stage|album_planned|catalog"` through the test pool; record results in specs/4117-mg-4117-album-stage-names-versions/quickstart.md

## Dependencies

T001 → T002-T005 → US1 (T006-T007) → US2 (T008-T009) → US3 (T010-T012) → US4 (T013) → T014-T017. US3 and US4 depend
only on the reader (T004). Parallel: T012 with T007 (different files).

## Implementation strategy

MVP = US1+US2 (the record's two false facts); US3-US4 make records checkable and keep old ones readable.

## Phase 8: Convergence

- [X] T018 (2026-12-24, group-logs/g4/test-all-1.log: album.stage_contract passed at 5ae0ef074e) Rerun `album.stage_contract` on the second shared build: it planted mg.album.stage/3 as the unknown version and failed once version 3 was read (q-try-9ad061f557); the planted version is 4 since bcf578fcd2 (tests/core_standalone/album_stage_check.cpp:142-145) per FR-005 (partial)
