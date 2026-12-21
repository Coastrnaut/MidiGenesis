# Quickstart: MG-2550

1. Build `mg_qt_tests` through the build token.
2. `ctest --preset agent-ninja-release -R "^(backlog\.r8_277\.ac01|test_plan_accelerando|test_ai|test_tempo_position)$"`
3. Expected: "trance, accelerando from 120 to 128 bpm" -> plan tempo 120, tempo_end 128, one rising tempo event per
   bar, each bar shorter than the previous; "trance at 120-128 bpm" -> one tempo event at 124 and no tempo_end.
   See [contract](contracts/plan-tempo-end.md).
