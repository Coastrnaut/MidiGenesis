# Tasks: MG-416 Piano keyboard

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/keyboard-contract.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 [P] Register S560 (Ableton Live 12 manual: 10.1 note ruler/piano ruler, 10.4.2 Previewing Notes) and S561 (Qt QKeyEvent::isAutoRepeat) for MG-416 (cite existing S151, S300) in docs/research/sources.json and docs/research/source-register.md; write docs/round3/research/piano-keyboard.md; run `python -I scripts/research_check.py`
- [X] T002 [P] Register CTests `core.pianoroll_keyboard` (PASS `pianoroll_keyboard_check: OK`) and `core.pianoroll_keyboard_oracle` (PASS `keyboard oracle: 768 values compared, 0 mismatches`) in tests/pianoroll.cmake

## Phase 2: Foundational

- [X] T003 Declare MiddleC, isBlackKey, keyLabel, LabelPolicy/labelPolicy, KeyRow, KeyboardLayout, keyboardLayout, keyAtY, keyDescription, AuditionOutput, RecordingAudition, KeyAudition in include/midigenesis/pianoroll/keyboard.h with stubs in src/pianoroll/keyboard.cpp
- [X] T004 Write tests/core_standalone/pianoroll_keyboard_check.cpp (with `--dump` mode printing `pitch convention label black` for 128 x 3) and tests/scripts/pianoroll_keyboard_oracle.py (independent recomputation: octave = pitch // 12 + middle - 5, sharp names, black pitch classes {1,3,6,8,10}); record the failing run in .autonomy/evidence/MG-416/red-phase.log

## Phase 3: User Story 1 - labels and geometry (P1)

- [X] T005 [US1] Tests: anchors (60 "C4", 61 "C#4" black, 0 "C-1", 127 "G9", 69 "A4"; C3: 60 "C3", 0 "C-2"; C5: 60 "C5"), out of range "" ; labelPolicy thresholds 6/7/11/12 ("<7 None, 7..11 COnly, >=12 All"); keyboardLayout rows equal Viewport::yOfPitch/rowHeight for row heights 1..64 x 24 scroll positions, only visible rows, pitch descending, octaveStart for pitch class 0; keyAtY inverse incl. -1 outside 0..127
- [X] T006 [US1] Implement labels, classification, policy, layout and keyAtY in src/pianoroll/keyboard.cpp

## Phase 4: User Story 2 - audition without stuck notes (P1)

- [X] T007 [US2] Tests: press/release pairing; slide off-before-on; cancel; release after cancel sends nothing; out-of-range move stops; second press stops first; no output -> pianoroll.audition_unavailable and nothing sent; setOutput stops on the old output; destructor stops; randomized >= 6,000 events: every On matched by exactly one Off, <= 1 sounding, silent after cancel
- [X] T008 [US2] Implement KeyAudition and RecordingAudition in src/pianoroll/keyboard.cpp
- [X] T009 [US2] Implement PianoKeyboardWidget (painting, mouse press/move/release, Escape, focusOutEvent, hideEvent, leaveEvent while pressed, destructor) in src/gui/pianoroll_keyboard.h/.cpp; add `viewportChanged` signal to LayeredRollWidget in src/gui/pianoroll_raster.h/.cpp

## Phase 5: User Story 3 - keyboard-only audition and scroll (P2)

- [X] T010 [US3] Implement Up/Down/PageUp/PageDown/Home/End focus movement with scroll-into-view through the roll viewport, Space press/release audition ignoring auto-repeat, wheel scroll forwarded to the roll, accessible name "Piano keyboard" and description "Piano key C4 (60), white key" in src/gui/pianoroll_keyboard.cpp
- [X] T011 [US3] Add tests/gui/test_layered_roll_keyboard.cpp (offscreen: press/slide/release events, Escape, focus loss, hide; keyboard-only navigation and Space; auto-repeat ignored; wheel scrolls roll and keyboard rows stay aligned; middle-C setting changes labels; song JSON unchanged; no output -> status text)

## Phase 6: Polish

- [X] T012 Release build -j 16; ctest -R "core\.pianoroll_|test_layered_roll|timeline" -j 16; core-only build and ctest; save .autonomy/evidence/MG-416/verification.log

Optional real validation (not part of this feature's evidence): hearing the audition through an instrument after MG-520; Narrator reading the focused key.

## Dependencies

Setup -> Foundational -> US1 -> US2 -> US3 -> Polish. T001/T002 parallel.

## Phase 7: Convergence

- [X] T013 Assert in tests/gui/test_layered_roll_keyboard.cpp that changing the middle-C label while a key sounds changes labels only (no note-off/on sent, the note sounds until release) per spec Edge Cases "Changing the middle-C convention while a note sounds" (partial)
