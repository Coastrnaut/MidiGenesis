# Converge MG-1966
Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-05 (outside converge, decision 446, dialogue A, A3; 5b)
Outcome: gaps
Reader: outside converge reader, batch 05

Entry points: CLI `midigenesis mgl compile` (cmdCompile src/cli/mgl_cli.cpp:639 -> printFlags(mgl::songFlags) :742),
`mgl validate --brief` (cmdValidate src/cli/mgl_cli.cpp:395-409), `mgl phrase-ends` (dispatch :1455 -> cmdPhraseEnds :966),
MCP song tools (src/mcp/tools/authoring_tools.cpp:84, inspection_tools.cpp:171 -> songFlags), studio CLI `studio song`
(src/cli/studio/studio_song.cpp:981 flags; :422-432 --accept-plan-value) and the studio AI song flow review
(src/gui/ai_song_flow.cpp:305 divergence text, :466 keep the brief's value) -> plan proposal builder
src/orchestration/llm_song_plan.cpp:797-802.

| ID | Entry-point caller (file:line chain) | Gate test (labels, result) | User-facing promise text (checked by) | Gap |
|----|----|----|----|----|
| FR-001 | mgl compile / MCP / studio song -> songFlags src/mgl/song_flags.cpp:156 -> addSilentSpans :66-88 (countsApart false) | mgl.silent_span (tier_gate) Passed | "bars A-B: no note starts on any track" song_flags.cpp:84 (mgl.silent_span checks bar and hint; message checked for the summary only) | - |
| FR-002 | song_flags.cpp:82,87 kMaxFlagsPerCode + summary | mgl.silent_span Passed (40 spans -> 32 flags, "; 40 such places in all") | summary text (checked) | - |
| FR-003 | mgl validate --lint -> lintPlan (engineCells) src/mgl/lint.cpp; proof is the parity test | mgl.precondition_parity (tier_gate) Passed (manifest of 137 plans + guide examples, seeds 1-4) | none | - |
| FR-004 | gaps closed in src/mgl/lint.cpp (research.md records them); compile unchanged | mgl.precondition_parity Passed (4 limit plans refused by lint) | none | - |
| FR-005 | mgl validate --brief -> briefValues src/cli/brief_options.cpp:148 -> checkPlanAgainstBrief src/mgl/semantic.cpp:648 | ai.plan_brief_precheck (tier_gate) Passed (all six codes, A aeolian = A minor, 0.6 BPM); cli.mgl_validate_brief_values (tier_gate) Passed (key, exit 5) | registry texts src/mgl/diagnostic_registry.cpp:268-275 (codes checked, texts not) | - |
| FR-006 | studio AI flow / studio song -> llm_song_plan.cpp:798-802 key divergence; adoptPlanValue :596, usesPlanValue :618, acceptPlanValueFields :622; studio_song.cpp:422-432 accept field; ai_song_flow.cpp:305,466 | ai.plan_brief_precheck Passed (divergence, draft keeps D minor, default keeps, accept gives C major, no brief key = plan's) | divergenceText llm_song_plan.cpp:558-564 "The plan proposes key C major; ..." (checked for "key C major") | - |
| FR-007 | mgl phrase-ends mgl_cli.cpp:1455 -> cmdPhraseEnds :966-980 -> phraseEnds src/mgl/phrase_ends.cpp:99, Json :163, text :155 | mgl.phrase_end_report (tier_gate) Passed; cli.mgl_phrase_ends (tier_gate) Passed (exit 0, schema) | usage line mgl_cli.cpp:113 (not checked); reasons "no next note", "not shorter" (checked) | - |
| FR-008 | phrase_ends.cpp:185-189 sources; no registry row; exit 0 regardless of flags | mgl.phrase_end_report Passed (sources >= 2); cli.mgl_phrase_ends Passed | sources texts (count checked) | - |
| FR-009 | diagnostic_registry.cpp:38,268-275 | core.r6_mgl_diag_registry (tier_gate) Passed; governance.r6_mgl_diag_registry_fresh (tier_fast,tier_gate) Passed | none | - |
| FR-010 | no grammar change; compile path unchanged | cli.mgl_compile_a, cli.mgl_compile_b (tier_gate) Passed; mgl.precondition_parity Passed | none | - |
| FR-012 | tests/fixtures/mgl/mg1966/parity-manifest.txt (fixed, 137 lines) + modelExamplesLintClean | mgl.precondition_parity Passed (plans > 100, limits >= 4) | none | - |
| FR-011 | planner reply is a core PlanDraft/planted plan; no provider | ai.plan_brief_precheck Passed (mg_core only) | none | - |
| SC-001 | as FR-001 | mgl.silent_span Passed (one_onset_12, short_12, held_9_16, pickup cases) | as FR-001 | - |
| SC-002 | as FR-003 | mgl.precondition_parity Passed | none | - |
| SC-003 | as FR-005/FR-006 | ai.plan_brief_precheck Passed checks the draft's key, not the generated song's key; CLI exit 5 registered for the key contradiction only (tempo and metre exit 5 not run through the CLI) | none | partial: generated key and CLI tempo/metre exits untested |
| SC-004 | as FR-007/FR-008 | mgl.phrase_end_report Passed; cli.mgl_phrase_ends Passed | none | - |
| SC-005 | song-flags schema text src/mgl/song_flags.cpp:199 (maxItems 129); no golden holds the schema text; interface index current | governance.interface_index (generated-staleness,tier_fast,tier_gate) Passed; cli.mgl_compile_* Passed | none | - |

## Gaps
1. SC-003 / US3 AC-1 (partial, test): no test generates the song after the review and reads its key (default D minor,
   C major only after `--accept-plan-value key`); ai.plan_brief_precheck stops at the draft. Convergence task T025.
2. SC-003 / US3 AC-3 (partial, test): `mgl validate --brief` exit 5 is registered only for the key contradiction
   (cli.mgl_validate_brief_values); tempo and metre contradictions are checked in the core test, not through the CLI.
   Task T026.
