# Tasks: Album shared-bible arm passes the bible to each song (MG-1235)

**Input**: spec.md, plan.md, data-model.md, contracts/album-bible-arm.md | Tests requested by the ledger acceptance.

## Phase 1: Setup

- [X] T001 Register CTest `ai.album_bible_arm` in tests/ai/album/album.cmake and include it from tests/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Declare BibleArmSong, BibleArmOptions (`songs` >= 1 else `album.bible_arm.songs`), BibleArmSongResult (`applied` subset of [key, tempo] in that order), BibleArmResult (`mg.album_bible_arm/1`), albumBibleId, bibleSystemBlock, applyBibleToPlan, realiseBibleArm in include/midigenesis/composer/album_bible_arm.h
- [X] T003 Implement albumBibleId (`bible-` + 16 hex of SHA-256 of the canonical bible JSON) and bibleSystemBlock in src/composer/album_bible_arm.cpp

## Phase 3: User Story 1 - the bible changes the songs (P1)

- [X] T004 [US1] Implement applyBibleToPlan (key kept when in the set, else nearest by circle-of-fifths steps, ties to the earlier key; tempos clamped to [min, max]) in src/composer/album_bible_arm.cpp
- [X] T005 [US1] Implement realiseBibleArm (request, send, plan from answer or brief, apply bible, compile at seed, SHA-256 of the SMF V3; errors album.bible_arm.provider and album.bible_arm.mgl naming the track) in src/composer/album_bible_arm.cpp
- [X] T006 [US1] Check AC-1 and the negative control in tests/ai/album/album_bible_arm_check.cpp: planted 2-song brief, same seed, 2/2 hashes differ; B's songs in C major at 120 and 90 BPM; C equals direct realisation; a bible holding the songs' keys and tempos gives equal hashes

## Phase 4: User Story 2 - every request names the bible (P1)

- [X] T007 [US2] Check AC-2 in tests/ai/album/album_bible_arm_check.cpp: the recording mock saw 2 requests per arm; both B requests' system text and records carry the bible id; 0 C ones do; record request_hash equals the audit digest of the request seen
- [X] T008 [US2] Check the error flows in tests/ai/album/album_bible_arm_check.cpp: empty song list, failing mock, unparsable plan

## Phase 5: Polish

- [x] T010 Connect the arm to the experiment command `studio auto album --arm shared-bible|independent` in src/cli/studio/studio_auto.cpp (FR-009, FR-010); not in the studio window, because it is an experiment arm
- [x] T011 Test cli.auto_album_bible_arm (tests/r6/autonomy/album/auto_album_bible_arm.cmake): hashes differ between the arms, rerun equal, project unchanged, refusals (written, not run)
- [X] T009 Build Release through the build token and run `ai.album_bible_arm` plus `^(governance|docs)\.` (run deferred to the final test run) (reader tick00, 2026-12-24: ai.album_bible_arm Passed in .autonomy/evidence/MG-1807/20261224T082002Z/test-product.log, 216 governance/docs tests run there, 100% passed)

## Dependencies

T001-T003 first; T004-T005 before T006-T008 (same files). MVP: US1 + US2 together (both P1).
