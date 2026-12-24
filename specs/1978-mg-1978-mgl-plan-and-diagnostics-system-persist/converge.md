# Converge MG-1978
Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-05 (outside converge, decision 446, dialogue A, A3; 5b)
Outcome: gaps
Reader: outside converge reader, batch 05

Entry points: (A) studio CLI `studio song` plan step -> checkLlmPlanReply src/orchestration/llm_song_plan.cpp:806-815
(lengthFit, at the kept tempo and metre) -> stored length_fit :105-110, read back :118-120 -> PlanAttemptView ->
planJson src/cli/studio/studio_song.cpp:329,338 (`length_fit`), out["plan"] :790, :1055; (B) composer AI flow
snapshot src/composer/ai_song_flow.cpp:87,126 (snap.note), shown by the studio window through src/gui/ai_song_flow.cpp:118
and by studio_song.cpp:1038; (C) CLI `midigenesis mgl validate --brief` src/cli/mgl_cli.cpp:413-421 ->
briefDurationSeconds src/cli/brief_options.cpp:173 -> checkPlanDurationAgainstBrief src/mgl/semantic.cpp:807.
Note: every box in tasks.md is unticked, but the code and tests exist at fc642405e1 (ticks are not evidence either way).

| ID | Entry-point caller (file:line chain) | Gate test (labels, result) | User-facing promise text (checked by) | Gap |
|----|----|----|----|----|
| FR-001 | A/C -> planLengthFit src/mgl/semantic.cpp:771 (sections, tempo and metre changes, pickup) | mgl.plan_duration_fit (tier_gate) Passed (pickup + two tempos = 174.1 s) | none | - |
| FR-002 | semantic.cpp:788-792 (max of 10% and one bar) | mgl.plan_duration_fit Passed (short_brief one-bar floor) | "(allowed 2:42 to 3:18)" (checked) | - |
| FR-003 | A: llm_song_plan.cpp:814 -> studio_song.cpp:338; B: composer/ai_song_flow.cpp:126 | mgl.plan_duration_fit Passed (core check); core.r6_studio_song_flow (tier_gate) Passed (lengthFitCase: exact text for 1:00 vs 3:00, none when fitting); composer snapshot note: no test | lengthFitText semantic.cpp:802-804 "The plan lasts 1:00; your brief asked for 3:00 (allowed 2:42 to 3:18)." (checked by core.r6_studio_song_flow and mgl.plan_duration_fit; not in the composer note) | partial: composer note untested |
| FR-004 | C: mgl_cli.cpp:413-421, warning, preview->ok unchanged; registry src/mgl/diagnostic_registry.cpp:266 | cli.mgl_validate_brief_duration (tier_gate) Passed; mgl.plan_duration_fit Passed (validate case) | "plan lasts {x}; the brief asks for {x} (allowed {x} to {x})" (checked by the cli test) | - |
| FR-005 | no brief length -> no fit (semantic.cpp, llm_song_plan.cpp:807); stored key absent = none :118; not in reasons/advisories | mgl.plan_duration_fit Passed (no_brief_length, stored_read_back, repair request digest unchanged) | none | - |
| FR-007 | formatMinSec semantic.cpp:796 | mgl.plan_duration_fit Passed; core.r6_studio_song_flow Passed | m:ss in the texts above (checked) | - |
| FR-006 | notice only; plan untouched (lengthFit is a view field) | mgl.plan_duration_fit Passed (kept_tempo: draft unchanged apart from the kept tempo) | none | - |
| SC-001 | as FR-003 / FR-004 | mgl.plan_duration_fit, core.r6_studio_song_flow, cli.mgl_validate_brief_duration Passed; core flow note not checked | as FR-003 | partial: composer flow note untested |
| SC-002 | as FR-005 | mgl.plan_duration_fit Passed; core.r6_studio_song_flow Passed (fitting plan: no length_fit) | none | - |
| SC-003 | mock replies only (mockScript in song_flow_check.cpp; scripted provider in plan_duration_fit_check.cpp) | core.r6_studio_song_flow, mgl.plan_duration_fit Passed | none | - |

## Gaps
1. FR-003 / SC-001 (partial, test): the composer AI flow's review note (src/composer/ai_song_flow.cpp:126), the surface
   the spec names first, gets the length sentence, but no gate test reads it (core.ai_song_flow does not check it).
   Convergence task T017.
