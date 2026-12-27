# Outside converge: MG-3950

- date 2026-12-24
- commit fc642405e1
- batch batch-00
- outcome converged

Entry points. (P) `studio song create --plan-prompt N --provider ...`: studio_song.cpp:369 `cmdSongCreate` -> :415-420
(range check `isPlanPromptVersion`, llm_song_plan.h:119, 1..`kPlanPromptVersionLast` = 10, :116) -> :542
`setPromptOptions` -> llm_song_plan.cpp:469 (version) -> :175 `systemPrompt` -> prompt_kit texts; reply check
llm_song_plan.cpp:1024 `PlanCheckOptions{..., ask.options.version}` -> :746 -> :216-217 `kitFindings` with
`planPromptAllowsDirections` (llm_song_plan.h:118); long plans long_plan.cpp:183. (S) `midigenesis mgl spec SPEC.json
[--prompt plan] [--plan PLAN] [--prompt-version 1|2]`: mgl_cli.cpp:1440-1443 -> :1038 `cmdSpec` -> :1053-1058 ->
:1070 `planFromSpecPrompt` (song_spec.cpp:463) / :1075 `checkPlanAgainstSpec` (song_spec.cpp:437, :450).

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 new versions of the six texts without the denial | (P) chain above -> prompt_kit texts (src/orchestration/prompt_kit.cpp) | core.prompt_directives_text; tier_gate; Passed | denial sentences (check.cpp:40-56) absent; checked | no |
| FR-002 corrected prompts say what each direction does | (P) chain | core.prompt_directives_text; tier_gate; Passed | "These change the notes: FOLLOW HARMONY on a THEME track ..." (check.cpp:38-39); checked | no |
| FR-003 "unless its track says FOLLOW HARMONY" | (P) chain (melody/form texts) | core.prompt_directives_text; tier_gate; Passed | kUnless text; checked (check.cpp:46-48) | no |
| FR-004 differs only in named statements | (P) chain | core.prompt_directives_text (undo replacements = older text, check.cpp:60-70); tier_gate; Passed | - | no |
| FR-005 older hashes kept | (P) chain | core.prompt_kit, core.songwriter_guide, core.prompt_voicing_text, core.plan_prompt_version_pinned; tier_gate; Passed | - | no |
| FR-006 versions 8-10 selectable, default 2 | (P) studio_song.cpp:415-420; default llm_song_plan.h:102/158 | core.studio_song_plan_prompt (11 refused, default 2, plan_prompt_check.cpp:221-249); core.prompt_kit_plan; mgl.served_guide_examples_lint_clean; mgl.repair_counterexamples; cli.studio_mgl_repair_counterexamples; tier_gate; Passed | "--plan-prompt must be a whole number from 1 to 10; nothing was saved or sent" (`studio.usage.plan_prompt`); code checked, text not | no |
| FR-007 spec text selectable by version, default 1 | (S) mgl_cli.cpp:1053-1058 -> :1070 -> song_spec.cpp:463 | cli.mgl_spec_prompt, cli.mgl_spec_prompt_default, cli.mgl_spec_prompt_directions, cli.mgl_spec_prompt_version_unknown, cli.mgl_spec_prompt_version_alone; tier_gate; Passed | "--prompt-version must be 1 or 2"; "--prompt-version goes with --prompt plan or --plan PLAN"; usage line mgl_cli.cpp:109-112 | no |
| FR-008 reply check follows prompt version; `lint.directive.no_effect` | (P) llm_song_plan.cpp:1024 -> :746 -> :217 | core.prompt_kit_plan (check.cpp:207-235); tier_gate; Passed | "track LEAD: FOLLOW TRACK BASS has no effect"; checked (prompt_kit_plan_check.cpp:235) | no |
| FR-009 spec check follows text version | (S) mgl_cli.cpp:1075 -> song_spec.cpp:437, :450 | cli.mgl_spec_directions_allowed, cli.mgl_spec_directions_refused, backlog.r8_332.* (song_spec_check, tests/mgl/CMakeLists.txt:811-819); tier_gate; Passed | findings text in cli tests | no |
| FR-010 each direction changes notes or loudness | n/a (test obligation) prompt_directives_text_check.cpp:260-300 | core.prompt_directives_text; tier_gate; Passed | planted "ignores VARIATION" named (:293) | no |
| FR-011 largest text <= 13,600 bytes | (P) composed text | core.prompt_directives_text (check.cpp:206-207); tier_gate; Passed | - | no |
| FR-012 no provider request, no "better" claim | n/a (process); tests use mock/no provider | all above offline; Passed | docs/cli/README.md:3658 says "1 to 10, default 2", no better-claim | no |
| SC-001 0 denial sentences in 8-10 and newest texts | (P) | core.prompt_directives_text; tier_gate; Passed | checked | no |
| SC-002 4 of 4 directions change notes/loudness | n/a (test) | core.prompt_directives_text; tier_gate; Passed | checked | no |
| SC-003 old hashes unchanged, default 2 | (P) | core.prompt_kit, core.songwriter_guide, core.studio_song_plan_prompt; tier_gate; Passed | checked | no |
| SC-004 0 `plan.kit.unrealised` for 8-10, same for 1-7 | (P) | core.prompt_kit_plan (check.cpp:224); tier_gate; Passed | checked | no |
| SC-005 four planted faults fail | n/a (test) | core.prompt_directives_text, core.prompt_kit_plan, core.prompt_kit; tier_gate; Passed | checked | no |

## Gaps

None. Note (not a gap): the studio window (src/gui/ai_song_flow.cpp:238-240) keeps the planner's default version and
offers no version choice; the spec asks for selection "wherever a version can be chosen", which the GUI does not offer.
The exact `studio.usage.plan_prompt` message text is not compared by a test (only its code).
