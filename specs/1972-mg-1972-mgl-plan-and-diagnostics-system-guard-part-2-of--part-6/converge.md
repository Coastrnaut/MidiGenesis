# Outside converge: MG-1972 (register warning before compile)
Date: 2026-12-24. Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z). Batch: batch-02 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (1)
The warning `mgl.sem.register_engine_fit` comes from the shared plan check, reached from `midigenesis mgl validate`, MCP
`mgl.validate`, `studio mgl validate` and the studio's MGL editor. The lint names the same engine, compile announces or refuses,
and `mgl.register_warning` plus the lint, corpus and registry tests passed in gate 2. One gap: no test checks that the
named engine is the first that fits in the fallback-chain order, or that the choice is the same on every run (FR-003).

Entry points: CLI `midigenesis mgl validate` -> src/cli/mgl_cli.cpp:1484 -> `cmdValidate` (:386) -> `mgl::checkPlan` (:395);
MCP `mgl.validate` -> src/mcp/tools/mgl_tools.cpp:120; CLI `studio mgl validate` -> src/cli/studio/studio_mgl.cpp:251-254; studio
MGL editor -> src/gui/mgl_editor.cpp:444-447 `MglEditorPanel::check`. All -> src/mgl/editor.cpp:378 `checkPlan` -> :400-402
`checkRegisterFit` -> src/mgl/arrangement.cpp:355-381 -> src/mgl/lint.cpp:692-724 `registerFit`. (No separate "workspace commit
preview" caller was found; `mgl inspect` uses `previewCompile`, which by design runs no engine, include/midigenesis/mgl/arrangement.h:114-116.)

| Item | (a) Caller from a product entry point | (b) Gate test (labels, result) | (c) Promise texts, checked by | Gap |
|---|---|---|---|---|
| FR-001 | entry -> checkPlan (editor.cpp:400) -> checkRegisterFit (arrangement.cpp:364-378: pitched tracks with REGISTER, track ENGINE and override engines, warning at /tracks/i/register) | mgl.register_warning (tier_gate) Passed; tests/mgl/register_warning_check.cpp:64 (exactly one), :68 (warning at /tracks/0/register) | hint "widen REGISTER or choose another ENGINE; the plan still compiles" (arrangement.cpp:377); not text-checked | None |
| FR-002 | `registerFitMessage` lint.cpp:732-740, `registerFitSentence` :726-730 | same test, Passed; :69-71 (engine, track, band, span, "it needs at least", example "e.g. C5.."), :73-75 (another engine whose own probe fits), :92-93 none fits | "engine X cannot play track 'T' in REGISTER a..b (n semitones); it needs at least m semitones, e.g. ...; or use Y, which works in a..b" / "; no built-in engine of role lead works in a..b"; checked :69-71, :92-93 | None |
| FR-003 | lint.cpp:705-722: requested engine skipped, `gen::fallbackChain(role)` then `reg.list(true)` of the role in catalogue order, first feasible probe wins | same test, Passed, but it only checks that the named engine is another engine and fits (:73-75); it never checks that it is the first fitting one in chain order or the same across runs | n/a | Order and repeatability not tested |
| FR-004 | warning only (`sink.warning`, arrangement.cpp:376); only checkPlan calls it, never compile (arrangement.h:114-116); no grammar change | mgl.register_warning Passed (:62-63 never an error, :99-100 clean plan gets none); core.r6_mgl_version_corpus (tier_gate) Passed | n/a | None |
| FR-005 | lint.cpp:310-316 `checkEngineRegisters` appends `registerFitSentence` to `lint.register.engine_minimum` | mgl.register_warning case lint_agrees Passed (:115-117: Error severity kept, old "narrower band" suffix gone, same engine named); core.mgl_lint, core.mgl_lint_engine_preconditions, cli.mgl_lint_* (tier_gate) Passed | lint hint text; checked :116-117 | None |
| FR-006 | compile path `mgl::compile` with engine fallback (announces `mgl.compile.engine_fallback`) or the engine's refusal | mgl.register_warning case compile_honest Passed (:131-143: a played compile must announce the fallback and keep notes in C5..E5; a failed one must name the engine's refusal) | "mgl.compile.engine_fallback" naming MELODY; checked :132, :138 | None |
| FR-007 | src/mgl/diagnostic_registry.cpp:289 entry ('w', stage 'a'), name text :41 | core.r6_mgl_diag_registry (tier_gate) Passed (every code literal registered and complete, tests/r6/mgl/diagnostics/registry_check.cpp:1-3); core.r6_mgl_diag_quality, governance.r6_mgl_diag_registry_fresh Passed | name "register cannot host engine" (:41); registry tests check completeness, not this text | None |
| FR-008 | `ProbeCache` keyed (engine, role, low, high), lint.cpp:693-698; one cache per checkRegisterFit (arrangement.cpp:358) | mgl.register_warning case timing Passed (:168-171: 8 narrow tracks, 8 warnings, adds under 1 s) | n/a | None |
| SC-001 | as FR-001/FR-002 on tests/fixtures/mgl/mg1972/narrow_lead.mgl | mgl.register_warning Passed; :64, :69-75 | n/a | None |
| SC-002 | as FR-004 | core.r6_mgl_version_corpus Passed; MGL fixture suites (core.mgl_lint, cli.mgl_lint_*) Passed | n/a | None |
| SC-003 | compile_honest case fails when notes are clamped without a message (:138-143); planted fault F3 not recorded: research.md has no record of F1-F3 and T013 is open (corrected 2026-12-30 from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, sha256 fd8a6bc80f, read at cd0451833d) | mgl.register_warning Passed | n/a | None |

## Gaps
- FR-003: no test that the named engine is the first fitting one in fallback-chain then catalogue order, or that the choice repeats run to run.
