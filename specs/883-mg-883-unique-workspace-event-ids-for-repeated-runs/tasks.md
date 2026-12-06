# Tasks: Unique workspace event ids for repeated pinned runs (MG-883)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/pinned-ids.md, quickstart.md
**Tests**: required (test-first): `core.ws_event_ids_per_run`, `cli.r6_studio_pinned_rerun`,
`cli.r6_song_create_resume_pinned`.

## Phase 1: Setup

- [X] T001 Confirm the repro on the current build (branch create twice on one project with `--seed 7 --clock 2026-01-01T00:00:00Z` exits 3 `ws.store.constraint`) and record it in research.md R1

## Phase 2: Foundational (core, Qt-free)

- [X] T002 Write tests/core_standalone/ws_event_ids_per_run_check.cpp (core.ws_event_ids_per_run): `pinnedRunSeed(s, 0) == s`; ordinals 1..64 give 64 distinct seeds, each equal on a second call; `pinnedRunOrdinal` on a MemoryWorkspaceStore counts only events created at the given ms (0 before any, 1 and 2 after pinned commits, unchanged by an event at another ms); two IdGenerators seeded with ordinal 0 and 1 mint no common identifier in 1000 draws; prints `ws_event_ids_per_run_check: OK`; register it in tests/CMakeLists.txt (mg_core_tests, Qt-free)
- [X] T003 Add `pinnedRunSeed(std::uint64_t seed, std::uint64_t ordinal)` to include/midigenesis/workspace/ids.h and src/workspace/ids.cpp ("returns seed for ordinal 0")
- [X] T004 Add `Result<std::uint64_t> pinnedRunOrdinal(StoreReader&, UtcTime clock)` to include/midigenesis/workspace/store.h and src/workspace/store.cpp ("events whose createdAt.ms equals clock.ms")

## Phase 3: User Story 1 - Repeat a pinned command (P1)

- [X] T005 [US1] Write tests/cli/studio/pinned/pinned_rerun.cmake (cli.r6_studio_pinned_rerun): two fresh imports of one song; on project A branch create b1 then b2 and song create with two briefs (the same brief twice is studio.song.exists by design), all pinned, all exit 0, no `ws.store.constraint`; on project B the same first commands give stdout byte-identical to A's first runs; on copy C (one earlier pinned write) the first brief's song create differs from A's only in identifier-carrying fields (content hashes equal); prints `cli.r6_studio_pinned_rerun: OK`; register in tests/cli/CMakeLists.txt, add to tests/r6/end_user_paths/honesty-reasons.json
- [X] T006 [US1] In src/cli/studio_core.cpp, after `host.openProject` and before `WorkspaceService::open`, when `--clock` and `--seed` are given read `pinnedRunOrdinal` from `access.store->read()` and reseed the id RNG with `pinnedRunSeed`; a read error fails the command with the store's code (FR-008)

## Phase 4: User Story 2 - Resume pinned (P1)

- [X] T007 [US2] Write tests/cli/studio/pinned/song_resume_pinned.cmake (cli.r6_song_create_resume_pinned): pinned `song create --until plan` then `--resume --until generate` with the same seed and clock on one project exits 0 and its draft content hash equals a straight pinned run to generate on a fresh copy; prints `cli.r6_song_create_resume_pinned: OK`; register and add to honesty-reasons.json

## Phase 5: User Story 3 - First runs unchanged (P2)

- [ ] T008 [US3] Run the existing studio golden and song tests (`ctest -R "^cli\.(r6_studio|r6_song)"`) and confirm no golden changed

## Phase 6: Polish

- [X] T009 [P] docs/cli/README.md: repeated pinned runs on a project (MG-883 change note)
- [ ] T010 Build, run the anchored ctest line, write evidence under .autonomy/evidence/MG-883/

## Dependencies

T002 before T003-T004; T003-T004 before T006; T005/T007 written before T006. US1 and US2 share T006.

## Implementation strategy

MVP = US1 (T002-T006); US2 is the MG-696 consumer; US3 is the regression guard.
