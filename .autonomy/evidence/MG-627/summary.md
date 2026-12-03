# MG-627 evidence summary (agent run, slot-4, 2026-12-03)

- Red phase: `red-phase.log` (10/10 check groups failed against the unchanged tools; tests written first).
- Builds: Release (`build-release.log`) and Qt-free core Release (`build-core-release.log`), /W4 /WX, no warnings or errors.
  No Debug build (owner speed rules).
- Tests:
  - core Release `mcp|candidate|workspace|cli\.`: 203/203 passed (`ctest-core-release.log`), includes
    `core.mcp_usability_standalone`;
  - Release `mcp|candidate|workspace|cli\.|role`: 282/282 passed (`ctest-release.log`);
  - Release `^(governance|docs|repo)\.`: 103/103 passed (`ctest-governance-docs.log`).
- Journey (`journey.log`, CTest `core.mcp_usability_standalone`): a SCRIPTED primed agent (fixed call sequence in the test, not
  a model, no provider) on the corpus song `rock_iron_road`: LEAD `melody.stepwise_ratio` (style `pop_rock`, calibrated,
  non-degenerate band 0.458..0.783) 0.406 below -> 0.491 within; gate passed on the stored candidate; 8 MCP calls
  (open_session, list_projects, open_project, score.summary, evaluate.metrics, evolve.search, evaluate.metrics,
  evaluate.gate), 0 failed; a repeat run gives the identical candidate revision. Symbolic metrics only; no listening.
- Degenerate band review: listed per style in `journey.log` (pop_rock 35/94, common_practice 43/95, electronic 25/95).
- Fixture refresh reasons: `fixtures-why.md`.
- Not performed (owner-gated): a real Claude Code session over MCP counting calls on a corpus song.
