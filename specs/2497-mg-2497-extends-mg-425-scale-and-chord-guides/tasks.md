# Tasks: MG-2497 Key source beside the note margin

**Input**: spec.md, plan.md, research.md, contracts/key-source.md
**Tests**: required (ledger test backlog.r8_224.ac01)

**CTest regex**: `^(backlog\.r8_224\.ac01|core\.pianoroll_guides|test_layered_roll_guides|gui\.roll_additions)$`

**Planted faults** (each must fail backlog.r8_224.ac01; PF-1 and PF-2 temporary, PF-3 in-test):
- PF-1: `guideLayer` without the pinned line (MG-425 as passed) -> "line present" fails.
- PF-2: `harmonyRegions` leaves `keyChangeBar` at -1 for every region (always "the song's key") -> the key-change cases and the random comparison fail.
- PF-3 (in-test): a reference that shows the stored bar without + 1 is compared with the product text and must disagree for every key change (guards the bar numbering).

## Phase 1: Setup

- [ ] T001 Read include/midigenesis/pianoroll/guides.h, src/pianoroll/guides.cpp (harmonyRegions 39-76, guideLayer 79-139, describeGuides 159-185), src/gui/pianoroll_raster.cpp (816, guideText 835-842), tests/core_standalone/pianoroll_guides_check.cpp (fixed 52-95, Oracle 96, randomized 123-214), tests/gui/test_layered_roll_guides.cpp and tests/pianoroll.cmake:171-175

## Phase 2: Foundational

- [ ] T002 In include/midigenesis/pianoroll/guides.h add `int keyChangeBar = -1;` to `GuideRegion` (comment: "scale regions: -1 = the song's key, else the stored 0-based bar of the key change that starts the region") and declare `std::string keySourceText(const GuideRegion& r);` and `std::string describeKeySource(const std::vector<GuideRegion>& regions, const GuideSettings& settings, Tick at);`
- [ ] T003 In src/pianoroll/guides.cpp `harmonyRegions`: carry the change's `bar` with each entry of `keys` (initial entry -1; the same-position pop keeps the later change), and set `keyChangeBar` on each scale region

## Phase 3: User Story 1 - the line beside the keyboard strip (P1)

- [ ] T004 [US1] In src/pianoroll/guides.cpp implement `keySourceText`: "Key <label>[ (unknown scale)], the song's key" or "Key <label>[ (unknown scale)], from the key change at bar <keyChangeBar + 1>"
- [ ] T005 [US1] In `guideLayer` (src/pianoroll/guides.cpp), when `settings.scale`, find the scale region with `start <= max(0, vp.tickAtX(0)) < end` and append `TextCmd{2, std::max(0, int(vp.height) - 14), keySourceText(r)}` (bottom-left) to the Label text batch; nothing when the scale guide is off
- [ ] T006 [US1] Create tests/core_standalone/pianoroll_key_source_check.cpp (links only mg_core; prints "pianoroll_key_source_check: OK"): fixed cases from contracts/key-source.md (C major with stored change {3, A minor}: left edge tick 0 -> "Key C major, the song's key", left edge at tick 5760 and 9000 -> "Key A minor, from the key change at bar 4"; two changes at stored bar 3 -> the later; stored change at bar 0 -> "from the key change at bar 1"; unknown scale; scale off and chord-only -> no line and `describeKeySource` ""; for every fixed case `describeKeySource(regions, settings, t)` equals the line text plus "." (SC-003); the line's position is x 2, y height - 14); randomized >= 1,000 songs with random key changes and scroll positions, comparing the line with an independent reading of `song.key`/`keyChanges` (latest change whose bar tick <= left-edge tick, later entry winning at equal bars, shown bar = stored + 1); PF-3 reference without + 1 must disagree on every key-change case
- [ ] T007 [US1] Register in tests/pianoroll.cmake after line 175: `mg_test_program(mg_core_tests pianoroll_key_source_check core_standalone/pianoroll_key_source_check.cpp)`, link mg_core, `mg_apply_flags`, `add_test(NAME backlog.r8_224.ac01 COMMAND mg_core_tests pianoroll_key_source_check)` with PASS_REGULAR_EXPRESSION "pianoroll_key_source_check: OK" and TIMEOUT 300 (comment `# MG-2497`)

## Phase 4: User Story 2 - spoken text (P2)

- [ ] T008 [US2] Implement `describeKeySource` in src/pianoroll/guides.cpp (`keySourceText(region at 'at') + "."` with the scale guide on, else ""), and in src/gui/pianoroll_raster.cpp `LayeredRollWidget::guideText()` append `" " + describeKeySource(regions, guides_, at)` when not empty (compute `harmonyRegions(*song_)` once)
- [ ] T009 [US2] Add to tests/gui/test_layered_roll_guides.cpp `offByDefaultAndToggles`: after K, `hasText(on, "Key C major, the song's key")` and the accessible description ends with "Key C major, the song's key."; after scrolling the view past the rig's key change, the line names the change and its shown bar; after K and J off the existing digest comparison still holds

## Phase 5: Polish

- [ ] T010 Run the CTest regex through the test token; apply PF-1 and PF-2 one at a time, record the failures of backlog.r8_224.ac01, revert; confirm core.pianoroll_guides and test_layered_roll_guides still pass unchanged apart from T009's additions

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007; T008 after T004; T009 after T005 and T008; T010 last.

## Parallel

T006 (test file) can be written beside T004-T005; T008 beside T006.

## Strategy

MVP = US1. Commit after T005, T007, T009, T010.
