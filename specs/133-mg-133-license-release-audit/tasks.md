# Tasks: MG-133 License release audit

**Input**: spec.md, plan.md
**Tests**: required (constitution §V). `[x]` = verified by gate evidence in `.autonomy/evidence/MG-133/`.

- [x] T001 Write tests in tests/scripts/test_sbom.py (red: .autonomy/evidence/MG-133/red-phase-test.log)
- [x] T002 Implement scripts/sbom.py and docs/licenses/review-register.md
- [x] T003 Green; gate Debug/Release; record evidence

## Dependencies

Tests before implementation; gate run after all tasks; evidence recorded last.
