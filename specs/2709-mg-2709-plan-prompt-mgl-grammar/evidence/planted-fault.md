# MG-2709 planted fault

- Fault: llmPlanRepairRequest (src/orchestration/llm_song_plan.cpp) ignored the option (`if (false && options.grammar ...)`).
- Build: mg_core_tests, rc 0 (one build with the other features' faults; independent tests).
- Result: ai.mg2709_plan_grammar failed: "mg2709_plan_grammar_check: FAIL b.system == a.system + block (line 40)".
- Restored with `git checkout`; rebuilt before the final runs.
