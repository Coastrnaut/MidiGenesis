# Outside converge: MG-2370
Date: 2026-12-24. Commit: fc642405e1. Batch: batch-03 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (1)
Skill result: tasks_appended (Phase 5, T012)

Note: tasks.md boxes T001..T011 are all `[ ]`, but the code and both tests exist on fc642405e1 and passed in gate 2; boxes
were not ticked (outside reader).

Entry chains:
- "MC": `midigenesis mgl compile PLAN` — src/cli/main.cpp:3718 runMglCommand → src/cli/mgl_cli.cpp:1486 cmdCompile →
  parser src/mgl/parser.cpp:1396-1400 (override THEME transforms) → arrangement src/mgl/arrangement.cpp:467 →
  compiler src/mgl/compiler.cpp:1094-1108 (copy varied, diagnostic at `.../theme_transforms/k`, origin appended).
  Formatter src/mgl/format.cpp:304-305 (`mgl format`); MGL JSON src/mgl/ast_json.cpp:585-587, :1029.
- "MS": composer role stage src/orchestration/specialists/specialist_stage.cpp:168-170 → reviseTheme / melodyProposal
  (melody specialist candidates; include/midigenesis/orchestration/melody_specialist.h:45,61 label).

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | MC | yes | backlog.r8_097.ac01 (tier_gate): chorus = verse +5, verse unchanged, theme/phrase counts equal, text and JSON round-trip, FRAGMENT refusal at the override path, `theme_transforms` without theme → mgl.schema.type, origin `theme:MAIN TRANSPOSE 5` | Passed | diagnostic "THEME X in section Y: ..." compiler.cpp:1099; coverage row src/mgl/coverage.cpp:131 | ac01 (code and path) | — |
| FR-002 | MC: transforms written only when non-empty (format.cpp:304, ast_json.cpp:1029) | yes | backlog.r8_097.ac01 (byte-equal without transforms); core.mgl_theme_follow (tier_gate) | Passed; Passed | — | — | — |
| FR-003 | MS: label is a struct field only; no CLI, MCP or studio output emits `scoreBasis` (no `score_basis` anywhere in src); the stage turns only the first candidate into a proposal whose rationale is unchanged | partial (carried, never shown) | backlog.r8_097.ac02 (tier_gate: mg_qt_tests test_orch_melody scoreBasisAndComponents, tests/unit/test_orch_melody.cpp:405) | Passed | "model estimate, not listening" (melody_specialist.h:45) | ac02 checks the field, not any shown text | label not visible to a person or agent from a product entry point |
| FR-004 | test requirement | n/a (process: test design) | backlog.r8_097.ac02 (recomputed expectancy, leap recovery, ending; order; unrecovered leap < 1) | Passed | — | — | — |
| FR-005 | no metric/registry/proposal change; core Qt-free | yes | test_orch_melody (tier_gate); governance.qt_free_core (tier_fast,tier_gate) | Passed | — | — | — |
| SC-001 | as FR-001 | yes | backlog.r8_097.ac01 | Passed | — | — | — |
| SC-002 | MS candidates of all four kinds carry the label and the stated score | yes (field level) | backlog.r8_097.ac02 | Passed | — | — | — (visibility counted under FR-003) |

## Gaps
1. FR-003: the "model estimate, not listening" label (include/midigenesis/orchestration/melody_specialist.h:45,61) is never written to any product output; the specialist stage (src/orchestration/specialists/specialist_stage.cpp:168-170) uses only the first candidate's proposal, so the promise "a developer or an agent reading a melody candidate sees that its score is a model estimate" is met only in the in-process struct and its test. No money/privacy/lost-work/wrong-notes flag.
