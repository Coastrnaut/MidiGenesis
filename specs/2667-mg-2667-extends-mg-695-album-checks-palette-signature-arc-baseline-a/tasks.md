# Tasks: Graded album timbre consistency (MG-2667)

**Input**: `specs/2667-mg-2667-extends-mg-695-album-checks-palette-signature-arc-baseline-a/` (plan, spec, research,
data-model, contracts/studio-album-timbre.md). Tests are requested (FR-006).

## Phase 1: Setup

- [ ] T001 Write `RESUME.md` in the spec folder and delete it in the last commit of MG-2667

## Phase 2: Foundational

- [ ] T002 Declare `TrackTimbre`, `AlbumTimbre`, `timbreConsistency(const Album&, const std::vector<const Composition*>&)` (errors ws.album.metrics on size mismatch) and `timbreToJson` in include/midigenesis/composer/album_metrics.h, fields as data-model.md ("null when parts = 0 or not measured"; status `measured` / `not_measured` / `not_applicable`)

## Phase 3: User Story 1 - graded reading (P1)

**Independent test**: `core.album_timbre_consistency`.

- [ ] T003 [US1] Implement `timbreConsistency` and `timbreToJson` in src/composer/album_metrics.cpp: pitched part = role not Drums/Percussion, channel != 9, at least one note; exact, family (program / 8), distance = 1 - exact; summary over tracks with parts > 0; statement "a descriptor of the declared palette, not a quality judgement"
- [ ] T004 [US1] Write tests/album/checks/album_timbre_check.cpp: planted compositions for scenarios 1-4 of story 1 (1.0/1.0/0.0; 0.75/0.75/0.25; family 1.0 with program 1; means over 3 measured, 1 not measured), the zero-parts track (nulls), duplicate palette programs, statuses, JSON identical on rerun
- [ ] T005 [US1] Register program album_timbre_check and CTest `core.album_timbre_consistency` (PASS_REGULAR_EXPRESSION "album_timbre_check: OK") in tests/core/CMakeLists.txt beside the MG-695 album checks

## Phase 4: User Story 2 - false positive rate (P1)

- [ ] T006 [US2] In tests/album/checks/album_timbre_check.cpp add 5 unrelated in-palette planted songs (different keys, tempos, notes): `checkAlbumConstraints` flags 0 of 5 and every exact is 1.0 (rate 0/5); a sixth with an off-palette part is the only flagged track and has exact < 1.0

## Phase 5: User Story 3 - the command (P2)

- [ ] T007 [US3] Create src/cli/studio/studio_album_timbre.cpp: `studio album timbre [--album TOKEN]`, reads the album revision's export inputs, outcome = timbre status, side effect read, catalogue params and output schema
- [ ] T008 [US3] Declare `addAlbumTimbreCommand` in src/cli/studio/studio_core.h and call it in src/cli/studio/studio_commands.cpp next to `addAlbumArcCommand`
- [ ] T009 [US3] Write tests/r6/album_arc/album_timbre.cmake (CTest `cli.album_timbre`): no album exit 7 ws.album.none; falling6 fixture with palette added via a planted album file in the test's work folder (no song versions) gives not_measured; the MG-702 fixtures (empty palette) give not_applicable; reruns byte-identical; register it in tests/cli/CMakeLists.txt and add the script to tests/r6/end_user_paths/honesty-reasons.json

## Phase 6: Polish

- [ ] T010 Regenerate the interface index (new command) and check 0 defects
- [ ] T011 Build `mg_core_tests midigenesis_ws midigenesis_studio_core mg_repo_check` and run `ctest -R "^(core\.album_timbre_consistency|cli\.album_timbre|core\.r6_album_(palette|arc_shuffle|dup_screen)|governance\.(interface_index|r6_test_honesty))$"`

## Dependencies

T002 -> T003 -> T004..T006; T007 needs T003; T008 after T007; T009 after T008; T010, T011 last.

## Parallel opportunities

T004/T006 (test file) and T007 (CLI file) are different files once T003 is in.

## Implementation strategy

MVP = US1 (core reading and its test). Then US2 assertions, then the command.
