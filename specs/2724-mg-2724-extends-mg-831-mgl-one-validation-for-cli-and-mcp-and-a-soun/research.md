# Research: MG-2724

- Decision: a separate top-level `pickup` part, outside `score_vs_plan`. Rationale: `failed` and the MG-2632 baseline
  count the fields of `plan_vs_brief`/`score_vs_plan`; a new field there would change those numbers for PICKUP plans.
- Decision: the downbeat is `barToTick(1)` of the song's time map. Rationale: the plan compiler writes the pickup as score
  bar 0 (timeline.cpp:111); a song from another source has no bar 0 pickup and the report then shows the difference.
- Decision: AC-2 is covered by `core.mgl_guide_examples_lint`. Rationale: any new finding on the pickup example fails it.
- Decision: AC-4 read as the header hints (spec Clarifications); wider reading flagged for a ruling.
