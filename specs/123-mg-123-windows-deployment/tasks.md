# Tasks: MG-123 Windows deployment

**Input**: spec.md, plan.md
**Tests**: required (constitution §V). `[x]` = verified by gate evidence in `.autonomy/evidence/MG-123/`.

- [x] T001 Write tests in tests/gui/test_studio.cpp (red: .autonomy/evidence/MG-123/red-phase-package-check.log)
- [x] T002 Implement install/CPack rules, scripts/check_package.py and studio transport
- [x] T003 Green; gate Debug/Release; record evidence

## Dependencies

Tests before implementation; gate run after all tasks; evidence recorded last.
