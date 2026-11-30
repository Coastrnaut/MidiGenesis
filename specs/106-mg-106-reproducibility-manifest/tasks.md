# Tasks: MG-106 Reproducibility manifest

**Input**: spec.md, plan.md
**Tests**: required (constitution §V). `[x]` = verified by gate evidence in `.autonomy/evidence/MG-106/`.

- [x] T001 Write tests in tests/unit/test_export.cpp (red recorded in .autonomy/evidence/MG-097/red-phase-build.log)
- [x] T002 Implement reproducibilityManifest and reproduce
- [x] T003 Green; gate Debug/Release; record evidence

## Dependencies

Tests before implementation; gate run after all tasks; evidence recorded last.
