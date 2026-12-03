# MG-626 evidence summary (agent run, slot-5, 2026-12-03)

- Red phase: `red-phase.log` (tests written first; core check failed 4 groups against unchanged sources).
- Builds: Release (`build-release.log`, `build-release-postmerge.log`) and Qt-free core Release
  (`build-core-release-postmerge.log`), /W4 /WX, no errors or warnings. No Debug build (owner speed rules).
- Targeted tests after merging main (MG-622, MG-616, MG-619):
  - core Release `mcp|candidate|workspace|cli\.`: 198/198 passed (`ctest-core-release.log`);
  - Release `mcp|candidate|workspace|cli\.|role`: 276/276 passed (`ctest-release.log`);
  - `governance|docs|repo`: 99/103; the 4 failures (round3/round4 migration negative, ledger_extend_negative,
    handoff_negative) are the known Round 5 ledger-extension governance failures on main, unrelated to MG-626 files.
- Journey (`journey.log`, CTest `core.mcp_authoring_standalone`): song.read -> mgl.compile_candidate -> song.export
  (refused, mcp.song.not_approved) -> song.export (MGL text + SMF): 4 MCP calls, no path argument. The person's approval
  between the two exports is a TEST SIMULATION through the workspace service API (ws::acceptStoredCandidate with the
  person's document bridge), labelled as such in the test; no real person approved anything and no real model was used.
- Fixture refresh reasons: `fixtures-why.md`.
- Not performed (owner-gated): a real Claude Code session against midigenesis_ws_mcp with the person approving in the studio.
