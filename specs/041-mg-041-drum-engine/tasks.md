# Tasks: MG-041 Drum engine

**Input**: spec.md, plan.md
**Tests**: required (constitution §V). `[x]` = verified by gate evidence in `.autonomy/evidence/MG-041/`.

- [x] T001 Write acceptance tests in tests/unit/test_generators.cpp (red recorded)
- [x] T002 Implement generateDrums
- [x] T003 Green 21/21; gate Debug/Release; record evidence

## Dependencies

Tests before implementation; gate run after all tasks; evidence recorded last.

## Follow-up (2026-12-03, paper/code mismatch item 15)

- [x] F001 The `energy` parameter description of every drums_* strategy states exactly what the engine does (0 to 0.5
  play the same base pattern; style thresholds above 0.5); engine output unchanged. Recorded under MG-621 (commit
  fix(MG-621), evidence .autonomy/evidence/MG-621/fix-item15-density-drum-energy-{red,green}.log).
