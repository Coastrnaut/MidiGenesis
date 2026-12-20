# Tasks: Chord-only song not empty; declared vs estimated key (MG-3782)

**Input**: plan.md, spec.md, contracts/key-rows.md, data-model.md

## Phase 1: Foundational

- [X] T001 Add `shell::songHasContent`, `KeyRow`, `keyRows`, `keyRowText` per contracts/key-rows.md ("estimated" empty = undefined; "mismatch false whenever estimated is empty"; declared = "the last key change at or before startBar, else song.key"; pitched = not Drums/Percussion role, not channel 10) in include/midigenesis/shell/song_content.h and src/shell/song_content.cpp
- [X] T002 [P] Core checks (content rule; matching, transposed and empty-section rows; key change; wording) in tests/core_standalone/shell_simple_check.cpp

## Phase 2: User Story 1 - A chord sketch is not an empty song (P1)

- [X] T003 [US1] Use `shell::songHasContent` for the NoNotes empty state in src/gui/panel_help.cpp (the Simple page's MG-1684 emptied rule keeps counting notes: its Listen and Export MIDI actions need notes, and it never labels the song empty)
- [X] T004 [US1] Offscreen slot `chordOnlySongNotEmpty` (chords-only song: no panel header shows the empty-song state; an empty song still does) in tests/gui/test_song_content_key.cpp, registered as `backlog.cap_0247.ac06_chord_only_song_not_empty` in tests/qt/CMakeLists.txt

## Phase 3: User Story 2 - Declared and estimated key side by side (P1)

- [X] T005 [US2] Read-only QLabel `inspectorKeyCheck` (accessible description "Declared and estimated key"; a label keeps its own text as its spoken name) filled from `keyRows` in `ContextInspectorPanel::refresh()` in src/gui/context_inspector.h and src/gui/context_inspector.cpp
- [X] T006 [US2] Offscreen slot `declaredVsEstimatedKey` (matching song: no MISMATCH; transposed copy: MISMATCH on song and sounding sections; empty section: "estimated undefined") in tests/gui/test_song_content_key.cpp, registered as `backlog.cap_0247.ac07_declared_vs_estimated_key`

## Phase 4: Polish

- [X] T007 Build; run both tests, shell_simple_check, the inspector and panel-help GUI tests, `backlog.cap_0243.ac02`, `^governance\.(interface_index|r6_test_honesty)$` and the UX inventory/capability checks; add any dropped-list or inventory row they require

## Dependencies

T001 -> T002, T003, T005; T003 -> T004; T005 -> T006 -> T007.
