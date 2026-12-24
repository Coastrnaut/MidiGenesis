# Outside converge: MG-1976 (lint names why an engine cell refuses: section length, chords or other)

Date 2026-12-24. Commit fc642405e1. Batch batch-04 (outside converge, decision 446 A3, 5b).
Outcome: converged. Gaps: 0.

Entry points (both turn engine cells on): CLI `mgl validate --lint` src/cli/mgl_cli.cpp:386 cmdValidate -> :448-451 lintPlan with
engineCells; MCP tool `mgl.lint` src/mcp/tools/mgl_tools.cpp:732 (registration) -> :149 runLint -> :183-185 lintPlan. Then
L = src/mgl/lint.cpp:742 lintPlan -> L:801 engine-cell block -> L:811 classifyRefusals -> C = src/mgl/compiler.cpp:947 classifyRefusal (C:60-84).
Gate tests (labels tier_gate, all Passed): `mgl.lint_engine_limits_in_context`, `core.mgl_lint_engine_preconditions`,
`cli.mgl_lint_engine_cells`, `core.r6_mgl_version_corpus`.

| Item | Caller from entry point | Gate test | User-facing text | Gap |
|---|---|---|---|---|
| FR-001 | L:837-854 cause on each lint.engine.precondition; JSON L:907 | mgl.lint_engine_limits_in_context (Passed) | - | none |
| FR-002 | L:839-848 section_length only below the measured song minimum (L:813-819 cached) | mgl.lint_engine_limits_in_context (section_length case) (Passed) | "section '<s>' is <b> bars; engine <e> needs at least <n> bars in a song" and hint "lengthen the section to <n> bars or choose another engine" (both checked word for word) | none |
| FR-003 | C:61-77 run on the song situation's chords; L:849-851 | mgl.lint_engine_limits_in_context (chords case) (Passed) | "engine <e> refuses the chords of section '<s>' ([code])" (checked); hint not checked | none |
| FR-004 | C:82 / L:842 else "other", today's message L:845 | mgl.lint_engine_limits_in_context; core.mgl_lint_engine_preconditions (Passed) | today's text | none |
| FR-005 | classification only with engineCells (L:801) | mgl.lint_engine_limits_in_context (default_unchanged); core.r6_mgl_version_corpus (SC-002) (Passed) | - | none |
| FR-007 | L:907 `cause` only when set; compiler.h:50 option default off | mgl.lint_engine_limits_in_context; cli.mgl_lint_engine_cells (Passed) | JSON key `cause` (checked) | none |
| FR-008 | C:60-84 two extra runs, discarded; L:813 one cached measurement per engine | mgl.lint_engine_limits_in_context ("classification adds exactly two runs"; timing case) (Passed) | - | none |
| FR-006 | fixtures tests/fixtures/mgl/mg1976/*.mgl | mgl.lint_engine_limits_in_context (Passed) | - | none |
| SC-001 | as FR-002/FR-003 | mgl.lint_engine_limits_in_context (Passed) | - | none |
| SC-002 | as FR-005 | core.r6_mgl_version_corpus (Passed) | - | none |
| SC-003 | a cause of all "other" fails the section_length and chords cases | mgl.lint_engine_limits_in_context (Passed); the planted fault itself was a one-time run (T013), not a standing test | - | none |

Notes (not code gaps): every task box in tasks.md is still open although the code, fixtures and tests exist (record keeping for the lead;
this converge ticks nothing). The chords hint text is not checked by a test.
