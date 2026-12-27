# Tasks: MG-1568 Fit view fits the selected clip

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [quickstart.md](quickstart.md)
**State**: spec ahead; every box stays open until built and run in a shared round. Tests first. The plant lives in the test only.
**Regex**: `^(backlog\.cap_0200\.ac02_fit_selected_clip|core\.pianoroll_clip_fit)$`

## Phase 1: Setup

- [ ] T001 In tests/pianoroll.cmake (pattern of lines 111-113 and 122-123) add `mg_test_program(mg_core_tests pianoroll_clip_fit_check core_standalone/pianoroll_clip_fit_check.cpp)`, link mg_core, `mg_apply_flags`, and `add_test(NAME core.pianoroll_clip_fit ...)` with PASS_REGULAR_EXPRESSION "pianoroll_clip_fit_check: OK"; in tests/qt/CMakeLists.txt register backlog.cap_0200.ac02_fit_selected_clip `COMMAND mg_studio_tests test_mg1568_fit_clip` (RESOURCE_LOCK qt-offscreen, TIMEOUT 300, the environment of line 986)

## Phase 2: User Story 1 - Fit to the clip I am working on (P1)

### Tests (first)

- [ ] T002 [P] [US1] Write tests/core_standalone/pianoroll_clip_fit_check.cpp: a song with three sections and two tracks; `tl::selectedClip` for two bass notes in section 2 returns that track, region 2, the section's begin/end and the lowest/highest bass pitch in section 2 (data-model.md: "track id, region index, begin and end tick of the region, lowest and highest pitch of the track's notes in it"); nothing for an empty selection, a selection across two sections, and a selection across two tracks; a song without sections gives the whole part as the clip
- [ ] T003 [P] [US1] Write tests/gui/test_mg1568_fit_clip.cpp through the main window's roll: select two bass notes in section 2, press X: the view's first and last visible ticks bracket section 2 within the fit margin and the bass pitch range is inside the visible rows; status "Fit clip: <track>, <region>" (<region> = the section's name, or "unsectioned part" for a gap); no selection: whole song (today); two sections selected: whole song and "No single clip selected; showing the whole song"; Z still fits only the selected notes; plant: the test computes today's result (`fitBounds(vp, songBounds(scene))`) and runs the first check against that view, which must fail (the key handler calls `fitSong` directly, so a subclass cannot replace it)

### Implementation

- [ ] T004 [US1] In include/midigenesis/timeline/navigation.h and src/timeline/navigation.cpp add `std::optional<ClipFit> selectedClip(const Composition&, const std::vector<roll::NoteTarget>&)` using `Timeline::build`, `regionAt` and the lane's clips
- [ ] T005 [US1] In src/gui/pianoroll_raster.cpp `fitSong` (1520-1530): after `manualHorizontalNavigation()`, use `selectedClip` and `fitBounds` when it gives a clip, with the two status lines; the too-wide case reuses the existing too-wide wording; `fitSelection` unchanged

## Phase 3: Polish

- [ ] T006 After the shared build: run the regex and tests/gui/test_layered_roll_tools.cpp (MG-418 fits) unchanged; record counts and the plant line in this file
- [ ] T007 Converge: table of FR-001..FR-003, SC-001, SC-002 and AC-2 to code line and assertion, by hand

## Dependencies

T001 first; T002 and T003 before T004 and T005; T006-T007 after the shared build.
