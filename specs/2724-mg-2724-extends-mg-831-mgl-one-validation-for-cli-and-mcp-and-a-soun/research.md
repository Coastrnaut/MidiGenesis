# Research: MG-2724

- Decision: a separate top-level `pickup` part, outside `score_vs_plan`. Rationale: `failed` and the MG-2632 baseline
  count the fields of `plan_vs_brief`/`score_vs_plan`; a new field there would change those numbers for PICKUP plans.
- Decision (changed 2026-12-31): the downbeat is `barToTick(1)` of the song's time map when the first bar is shorter than the second, else 0.
  Rationale: the plan compiler writes the pickup as score bar 0 (timeline.cpp:111); a song from another source has no pickup bar.
- Places of the assertions named in the spec: src/mgl/parser.cpp:50-66 (header hints), src/mgl/semantic.cpp:384-385 (engine hints),
  tests/mgl/guide_examples_lint_check.cpp:46-57 (the frozen list of the guide examples).
- Decision: AC-2 is covered by `core.mgl_guide_examples_lint`. Rationale: any new finding on the pickup example fails it.
- Decision: AC-4 read as the header hints (spec Clarifications); wider reading flagged for a ruling.
