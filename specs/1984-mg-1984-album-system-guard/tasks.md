# Tasks: Album bible guard with one repair turn (MG-1984)

**Input**: plan.md, spec.md, data-model.md, contracts/album-bible-check.md

## Phase 1: Setup

- [X] T001 Register driver modes in tests/core/CMakeLists.txt: `bibleguard` as `backlog.cap_0417.ac01_guard_album_bible_one_repair_turn` and `biblecheck:album_bible_check` in the G147 foreach; dropped-list row for cli.studio.album_bible_check; parity entry `album bible-check` in tests/cli/studio/parity/parity-map.json

## Phase 2: Foundational

- [X] T002 Core guard in include/midigenesis/composer/album_bible_guard.h and src/composer/album_bible_guard.cpp: schema `mg.album.bible_guard/1`; BibleCandidate {album, songs}; checkBible with checks key, motif, register, name ordered "by track (album order), check, then item"; guardBible with kBibleGuardRepairTurns = 1 (one call, recheck, stop); outcomes passed | repaired | failed_after_repair; JSON per data-model.md

## Phase 3: User Story 1 (P1)

- [X] T003 [US1] Test mode `bibleguard` in tests/cli/studio/album_g147/album_g147_check.cpp: clean candidate passed with 0 calls; wrong key repaired with 1 call; fix-on-second-call step failed_after_repair with 1 call; part-name-only defect found; motif and register defects found; a step returning nothing
- [X] T004 [US1] Command `album bible-check` in src/cli/studio/studio_album_bible_check.cpp (studio_core.h, studio_commands.cpp): read-only, outcomes passed | findings, repair_turns 0
- [X] T005 [US1] Test mode `biblecheck`: findings on a stored album, byte-identical rerun, album head unchanged
- [X] T006 [US1] Build through the token and run both tests

## Phase 4: Polish

- [X] T007 Regenerate catalogues and run governance.interface_index, governance.r6_test_honesty, core.r6_studio_catalog_schema and the cli parity tests

## Dependencies

T001, T002 -> T003; T002 -> T004 -> T005 -> T006 -> T007.
