# Implementation Plan: MG-3538

**Input**: spec.md. C++20, no new library, core part without Qt.

| Part | File |
|------|------|
| Number, limits, tokens, text, advisories | new `include/midigenesis/orchestration/song_layers.h`, `src/orchestration/song_layers.cpp` |
| Prompt text | `src/orchestration/prompt_kit.cpp` |
| Brief and draft field | `src/composer/brief.cpp`, `src/orchestration/plan_editing.cpp` and their headers |
| Request, check, review row | `src/orchestration/llm_song_plan.cpp`, `src/orchestration/plan_report.cpp` |
| Tuning | new `include/midigenesis/theory/low_tuning.h`, `src/theory/low_tuning.cpp`; `src/mgl/lint.cpp`, `src/mgl/compiler.cpp`, `src/mgl/arrangement.cpp`, `src/analysis/analysis.cpp`, `src/generators/edit.cpp` |
| Further limits | `src/ai/ai.cpp`, `src/composer/album.*`, `src/orchestration/variants/variant_jobs.cpp`, `src/orchestration/contextual_actions.cpp` |
| Command | `src/cli/studio/studio_song.cpp`, command catalog page |
| MCP | `src/mcp/resources.cpp`, protocol page, recorded prompt list |
| Window | `src/gui/brief_panel.*`, `src/gui/ai_song_flow.*`, `src/gui/ai_connection.*`, `src/gui/studio_shell.cpp`, capability map |

**Constitution check**: core stays free of Qt; nothing is sent without consent; limits are not raised; no silent change. Pass.

Not changed: `src/export` (MG-3539, MG-3540), the album prompts, the role context, recorded runs.
