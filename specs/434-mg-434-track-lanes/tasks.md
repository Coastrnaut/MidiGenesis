# Tasks: MG-434 Track lanes

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/lanes-contract.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 Write docs/round3/research/track-lanes.md (S510, S427 registered for MG-434); run `python -I scripts/research_check.py`
- [X] T002 Register CTest `core.timeline_lanes` (`timeline_lanes_check: OK`) in tests/timeline.cmake

## Phase 2: Foundational

- [X] T003 Declare lanes.h and selection.h per contracts/lanes-contract.md and extend TimelineFrame in include/midigenesis/timeline/render.h (scene, palette, theme, layers, activeTrack, selectedTracks)
- [X] T004 Write tests/core_standalone/timeline_lanes_check.cpp: SC-001 colour/pattern equality of laneStyle with makeRenderTheme().trackColor and the roll noteStyle pattern for track IDs 1..60 x {Light, Dark, HighContrast} x {no custom, accepted custom, rejected custom}; density oracle (brute force per column with "start < b and end > a", b = max(a + 1, firstTickAtX(x + 1))) on fixed and >= 100 randomized lanes at several zooms incl. > 1 px per tick; cue truth table over all 16 mute/solo/lock/other-solo combinations; SharedSelection property test (>= 500 random ops incl. hidden layers, unknown IDs, removals via reconcile): listener called exactly once per serial change, no-ops silent, active in tracks, layer model active equals shared active whenever syncActiveLayer succeeds, refusals return pianoroll.layer_hidden/unknown_track and leave the layer model unchanged; laneAt mapping; draw list: clip blocks (Ghost) equal clipRect + header offset with the lane colour/pattern, MG-433 Active-layer rects still only markers, active lane Thick outline, "No tracks"; song byte-identical; renaming and reordering tracks leaves every lane style unchanged (style keyed by ID)
- [X] T005 [P] Extend tests/gui/test_timeline_view.cpp: clicking a lane header selects its track in the SharedSelection and the TrackLayerModel; Up/Down move the active lane; an external selectTrack highlights the lane (draw list shows the Thick outline on that lane); a hidden layer's refusal appears in statusText(); the song is unchanged
- [X] T006 Stub src/timeline/lanes.cpp, src/timeline/selection.cpp and record the failing run in .autonomy/evidence/MG-434/red-phase.log

## Phase 3: User Story 1 - where each track plays (P1)

- [X] T007 [US1] Implement laneStyle, columnSpan, densityStrip (query the scene track's interval index over the visible ticks; per note test only columns xOfTick(start) - 1 .. xOfTick(end) + 1), clipRect in src/timeline/lanes.cpp
- [X] T008 [US1] Extend buildTimelineDrawList in src/timeline/render.cpp with lane separators, clip blocks (Ghost, lane colour, labelInk stroke, lane pattern), density bars (Overlay; height max(1, count x (laneHeight - 6) / max)), "No tracks"; lanes whose top is at or below the layout height are skipped

## Phase 4: User Story 2 - mute/solo/lock cues (P1)

- [X] T009 [US2] Implement laneCues and anySolo in src/timeline/lanes.cpp (badges "M S L" order; description "<name>, track <id>: <n> notes in <c> clips[, muted][, solo][, locked][, silent (another track is soloed)]") and draw "<name>  <badges>" in the header

## Phase 5: User Story 3 - synchronized selection (P1)

- [X] T010 [US3] Implement SharedSelection (sorted unique tracks; active 0 or in tracks; serial + listeners once per effective change), reconcile, syncActiveLayer in src/timeline/selection.cpp; draw selected lanes Thin and the active lane Thick (Selection layer)
- [X] T011 [US3] Extend ArrangementTimelineView (src/gui/timeline_view.{h,cpp}): setSelectionModel, setLayerModel, roll::Scene rebuilt with the timeline, laneAt on click (header or canvas below the marker row), Up/Down over all lanes (including lanes not drawn), trackActivated signal, repaint on selection notifications, reconcile on document change, sync refusal text in statusText()

## Phase 6: Polish

- [X] T012 Release build -j 16; ctest -R "core\.timeline_|test_timeline_view" -j 16; core-only build + ctest; save .autonomy/evidence/MG-434/verification.log

## Dependencies

Setup -> Foundational -> US1 -> US2 -> US3 -> Polish; T005 parallel with T004.

## Implementation Strategy

MVP = US1 (coloured lanes matching the roll); US2 adds cues; US3 adds the shared selection.

## Phase 7: Convergence

- [X] T013 Add ArrangementTimelineView::setTheme(roll::Theme) (timeline theme tokens and lane styles follow the roll's theme) and test lane clip colours equal makeRenderTheme(...).trackColor in the Dark theme in tests/gui/test_timeline_view.cpp, per FR-002 (partial)
- [X] T014 Expose the active lane's cue description (laneCues) through statusText()/accessibleDescription after lane selection in src/gui/timeline_view.cpp and test it, per FR-004 / US2 (partial)
