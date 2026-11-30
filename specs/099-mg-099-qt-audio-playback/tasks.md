# Tasks: MG-099 Qt audio playback

**Input**: spec.md, plan.md
**Tests**: required (constitution §V). `[x]` = verified by gate evidence in `.autonomy/evidence/MG-099/`.

- [x] T001 Write tests in tests/qt/test_playback_library.cpp (red recorded in .autonomy/evidence/MG-099/red-phase-build.log)
- [x] T002 Implement PcmSource, PreviewPlayer and smokeTestDefaultOutput
- [x] T003 Green; gate Debug/Release; record evidence

## Dependencies

Tests before implementation; gate run after all tasks; evidence recorded last.
