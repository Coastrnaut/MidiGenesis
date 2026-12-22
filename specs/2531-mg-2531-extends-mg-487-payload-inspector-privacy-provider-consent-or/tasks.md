# Tasks: MG-2531 Excluded-bar listing for the payload preview

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/excluded-bars.md](contracts/excluded-bars.md)
**Tests**: requested by the spec (FR-007, CTest `backlog.mg2531.ac01`).

## Phase 1: Setup

- [ ] T001 Declare `contextSongBars(const Composition&)` and `contextTrackRefs(const Composition&, const PrivacyPolicy&)` in include/midigenesis/ai/context_scope.h and define them in src/ai/consent/context_scope.cpp by calling the existing internal `songBars` and `trackRefs` (builder bytes unchanged)
- [ ] T002 Declare `ExcludedBarRow` (reason "`outside_selection`, `private_track` or `private_region`", track "empty for `outside_selection`", firstBar "1-based, >= 1", lastBar "1-based, inclusive, >= firstBar, <= song bars"), `ExcludedBarListing`, `excludedBars()`, `checkExcludedBars()` and `excludedBarsText()` in include/midigenesis/ai/excluded_bars.h (Qt-free)

## Phase 2: User Story 1 - the musician sees which bars are not sent (P1)

**Independent test**: 20-bar song, selection bars 5-12, one private region; the rows and the text line are as in US1.

- [ ] T003 [US1] Implement `excludedBars()` in src/ai/consent/excluded_bars.cpp: validate the scope with the same codes as `buildScopedContext`; clip the selection to `contextSongBars`; outside-selection rows before and after the selection; private-track rows for selected private tracks; private-region rows per selected non-private track (own and track-0 regions, open-ended to the song's end, clipped to the selection, merged when overlapping or adjacent); FR-003 order
- [ ] T004 [US1] Implement `excludedBarsText()` in src/ai/consent/excluded_bars.cpp with the FR-004 wording for non-empty and empty listings

## Phase 3: User Story 2 - the listing cannot drift from what is sent (P1)

**Independent test**: the cross-check accepts the real listing and rejects two planted listings.

- [ ] T005 [US2] Implement `checkExcludedBars()` in src/ai/consent/excluded_bars.cpp: `excluded.row` (bounds, reason), `excluded.range` (outside rows differ from the song bars outside `context.scope`), `excluded.sent_bar` (a listed bar holds a note of the listed track, any track for outside rows; a note's bar is the first number of its row)
- [ ] T006 [US2] Write tests/ai/privacy/mg2531_excluded_bars_check.cpp: fixtures (selection in the middle, at the start, at the end, past the end, whole song; private region, open-ended region, track-0 region, overlapping and adjacent regions, private selected track, region on an unselected track); independent oracle per bar from the song and scope; context bytes digest before and after equal; the real listing passes `checkExcludedBars`
- [ ] T007 [US2] Planted faults in the same test: a listing with one outside range removed and a listing naming a sent bar as private; both rejected, printing `planted fault (...): caught`

## Phase 4: Polish

- [ ] T008 Register `backlog.mg2531.ac01` (PASS_REGULAR_EXPRESSION `mg2531_excluded_bars_check: OK`, TIMEOUT 300) in tests/privacy_provider_r7.cmake
- [ ] T009 Add the sorted row for `backlog.mg2531.ac01` to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [ ] T010 Configure, build mg_core_tests through the build token, run `^backlog\.mg2531\.ac01$` and the existing context-scope tests through the test token

## Dependencies

T001, T002 -> T003, T004 -> T005 -> T006, T007 -> T008, T009 -> T010.

## Parallel

T001 and T002 touch different files; T008 and T009 likewise.

## Strategy

MVP is User Story 1 (listing and text); User Story 2 adds the cross-check and the planted faults.
