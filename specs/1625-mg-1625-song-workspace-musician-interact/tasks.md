# Tasks: MG-1625 musician interactions with the song workspace

**CTest regexes**:
- AC-1 `^backlog\.cap_0226\.ac01_audition_each_conflict_side$` (part A)
- AC-2 `^backlog\.cap_0226\.ac02_duplicate_identity_details_before_choice$` (part B)
- AC-3 `^backlog\.cap_0226\.ac03_onset_lock_allows_pitch_change$` (part A)
- AC-4 `^backlog\.cap_0226\.ac04_empty_states_distinct$` (part B)
- All: `^backlog\.cap_0226\.ac0[1-4]_`
**Area regex**: `^(backlog\.cap_0226|backlog\.cap_0573|backlog\.cap_0192|core\.r6_semantic_merge|core\.shell_|core\.workspace_|cli\.)`

**Planted faults** (local, reverted before any commit; each must make its test fail):
- `planted-different-bars` (AC-1): the incoming side's region is computed from its own item only.
- `planted-all-incoming` (AC-1): other conflicts also take the incoming side.
- `planted-staged-written` (AC-1): the audition changes `staged.proposed`.
- `planted-silent-relink` (AC-2): `duplicateChoice` relinks on its own.
- `planted-linked-dropped` (AC-2): `rebuildLibrary` ignores `linked` (entry ambiguous again).
- `planted-onset-moves` (AC-3): the pitch edit also moves the note by 1 tick (refused by the lock: test fails).
- `planted-same-empty` (AC-4): `libraryEmptyState` returns the no-songs text when songs exist.

## Phase 1: Setup

- [ ] T001 Merge main into the slot branch; re-run `cmake --preset windows-msvc-ninja` (new files in globbed src/ modules);
  build Release with the build token

## Phase 2: User Story 1 - Hear each side of a conflict (P1, part A)

- [ ] T002 [US1] Create include/midigenesis/workspace/conflict_audition.h and src/workspace/conflict_audition.cpp:
  `struct ConflictAudition{bool audible; std::string reason; transport::LoopRegion region; std::vector<std::pair<std::string,
  Composition>> sides;}`, `Result<ConflictAudition> conflictAudition(const StagedMerge&, const std::string& key)` and
  `Result<audio::Buffer> renderConflictSide(const ConflictAudition&, std::string_view side)` as in plan.md (sides from
  `resolveConflicts` with only `key` set, others KeepCurrent; base side only when TakeBase is in the row's options and
  the base value is present; bars: union of the item's span on every side, `planLoopRegion(song, from, to, 1, 1)`; track
  rows: first 8 bars with notes of that track on any side; plan, constraint and lock rows: audible=false, reason "This
  conflict has no sound to play: " + reasonText); Qt-free
- [ ] T003 [US1] Create tests/core_standalone/conflict_audition_check.cpp (header "MG-1625 backlog.cap_0226.ac01_audition_each_conflict_side";
  MemoryWorkspaceStore, draft branch changing note 5's pitch at bar 3 while main changes it too): 3 sides with equal
  `region` (bars 2-4); current and incoming renderings differ; `staged` JSON identical before and after; plan conflict
  -> audible false with the reason; unknown key -> ws.merge.resolution; `renderConflictSide` with RenderOptions maxSeconds
  0.5 -> audio.too_long and `staged` still identical; print `conflict_audition_check: OK`
- [ ] T004 [US1] tests/workspace/CMakeLists.txt after line 60: `mg_test_program(mg_core_tests conflict_audition_check
  core_standalone/conflict_audition_check.cpp)`, link mg_core, `mg_apply_flags`, `add_test(NAME
  backlog.cap_0226.ac01_audition_each_conflict_side ...)`, PASS_REGULAR_EXPRESSION "conflict_audition_check: OK", TIMEOUT 300

## Phase 3: User Story 3 - Pitch change under an onset lock (P2, part A)

- [ ] T005 [US3] Create tests/core_standalone/onset_lock_pitch_check.cpp (header "MG-1625 backlog.cap_0226.ac03_onset_lock_allows_pitch_change"):
  workspace song with a time lock (RegionLock aspect "time", bars 1-4, `setRegionLocks`) committed; `roll::applyEdit` Move
  with deltaTick 0, deltaPitch +2 on a locked note; commit through WorkspaceService succeeds; re-read head: that note's
  pitch +2, every note's start and duration equal to before; print `onset_lock_pitch_check: OK`. Song kinds: workspace
  songs (classic .mgproj after MG-3928)
- [ ] T006 [US3] tests/workspace/CMakeLists.txt after T004's block: register `backlog.cap_0226.ac03_onset_lock_allows_pitch_change`
  the same way ("onset_lock_pitch_check: OK")

## Phase 4: User Story 2 - Copy or relink (P2, part B)

- [ ] T007 [US2] include/midigenesis/workspace/library_index.h and src/workspace/library_index.cpp: `std::optional<std::string>
  linked` in LibraryEntry; JSON key "linked" written only when set (libraryToJson ~line 95) and read when present
  (libraryFromJson ~line 151); `rebuildLibrary` (234-290) keeps `linked` from `previous` and, when ambiguous and `linked`
  is one of the sighted paths, sets path = linked, state Ok, keeps `locations`; add `struct DuplicateChoice`,
  `duplicateChoice(const LibraryIndex&, const WorkspaceSighting&)`, `relinkEntry(LibraryIndex&, const WorkspaceId&, const
  std::string&)` (error ws.library.not_a_location)
- [ ] T008 [US2] src/cli_ws/ws_cli.cpp `library resolve` (1470-1513): when ambiguous print and add to JSON each candidate's
  facts from the entry's `locations`; new verb `relink ID PATH` (refuse ws.library.not_a_location; save; "linked to PATH;
  no workspace was changed"); usage text updated
- [ ] T009 [US2] Create tests/core_standalone/duplicate_identity_choice_check.cpp (header "MG-1625 backlog.cap_0226.ac02_duplicate_identity_details_before_choice"):
  two sightings of one identity (A with 3 versions, B with 5); `duplicateChoice` lists both with 4 facts and leaves the
  index unchanged; `relinkEntry(B)` then `rebuildLibrary` with both sightings keeps path B, state ok; without relink the
  entry is ambiguous with 2 locations; relink to an unknown path -> ws.library.not_a_location; a library JSON without
  "linked" re-saves byte-identically; print `duplicate_identity_choice_check: OK`
- [ ] T010 [US2] tests/workspace_import.cmake after line 76: register `backlog.cap_0226.ac02_duplicate_identity_details_before_choice`

## Phase 5: User Story 4 - Distinct empty states (P3, part B)

- [ ] T011 [P] [US4] Create include/midigenesis/shell/library_empty.h and src/shell/library_empty.cpp: `struct LibraryEmpty{std::string
  reason, actionId, actionLabel;}`, `std::optional<LibraryEmpty> libraryEmptyState(std::size_t stored, std::size_t shown,
  std::string_view query)` with the texts of contracts/interactions.md
- [ ] T012 [US4] Create tests/core_standalone/library_empty_state_check.cpp (header "MG-1625 backlog.cap_0226.ac04_empty_states_distinct"):
  (0,0,"") -> no-songs text + actionNewSong; (4,0,"waltz") -> text names "waltz" + actionClearSearch; texts and actions
  differ; (4,2,"waltz") -> nullopt; register in tests/shell.cmake after line 125 as `backlog.cap_0226.ac04_empty_states_distinct`

## Phase 6: Splits for the studio window slot (not built here)

- [ ] T013 [US1] (split) src/gui/merge_dialog.cpp: a play button per side for the selected conflict (renderConflictSide
  through the existing player); the no-sound reason shown instead
- [ ] T014 [US2] (split) src/gui/mainwindow.cpp open path: when `duplicateChoice` returns a value, a dialog with both
  locations' facts and the buttons "Keep as a separate copy" and "Relink to this location"
- [ ] T015 [US4] (split) src/gui/panel_help.cpp:398-404 uses `libraryEmptyState`; src/gui/panels.cpp LibraryPanel gets
  `clearSearch()` behind actionClearSearch

## Phase 7: Polish

- [ ] T016 Run the four regexes and the area regex through the test token; apply each planted fault, confirm failure, revert
- [ ] T017 Report per part

## Dependencies

Part A: T001 -> T002 -> T003 -> T004; T005 -> T006. Part B: T007 -> T008, T009 -> T010; T011 -> T012. Parts A and B
touch disjoint files except the registration files. Splits wait on their core task.

## Strategy

Part A (about 2.5 h) first; part B (about 2 h) next or in another slot. Qt-free; offline; no provider, spend or metric rows.
