# Tasks: Pad and bass degeneracy guard

**Tests**: written and compiled, never run (owner 2026-12-12). T007 is the deferred run.

- [ ] T001 [US1] Declare `PadBassFinding`, `padBassFindings`, `guardPadBassLine`, `ComposeRequest::guardPadBass` in `include/midigenesis/generators/song.h`
- [ ] T002 [US1] Implement them and the opt-in step in `composeSong` in `src/generators/song.cpp` (FR-001..FR-005)
- [ ] T003 [P] [US1] Write `tests/core_standalone/pad_bass_guard_check.cpp`; register `backlog.cap_0182.ac02_pad_bass_degeneracy_guard` in `tests/generators/CMakeLists.txt`
- [ ] T004 Post requests (AC-1 to the GUI lane, default decision, switch, audit rows) in docs/lab/macos.md
- [ ] T005 Build both macOS trees with warnings as errors
- [ ] T006 Read the whole diff (default route untouched)
- [ ] T007 Deferred to the owner's final test run: run the test; until then "written, not run"
