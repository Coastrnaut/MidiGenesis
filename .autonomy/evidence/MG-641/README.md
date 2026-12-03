# MG-641 evidence: Round 5 scripted journeys

Source: branch `feat/mg-641-scripted-journeys` from main df3281c4; implementation commit c14666c6, spec update d96aa652.
Divergence: MG-640 not started; MG-620/621/628/632..639 not merged at the time. The journeys use main as it was, and
`specs/641-mg-641-round-5-scripted-journeys/contracts/round5-journeys.md` lists which pending feature extends which journey.

All providers are scripted mocks (`ai::ScriptedModelProvider`, isMock true), labelled `mock` in every record and never
counted as real. No provider calls, no spend.

| Log | What |
|---|---|
| red-phase.log | journeys before oracles existed (missing-oracle failures) |
| configure.log | Release configure |
| release-targeted.log | core.round5_journeys, docs.round5_journey_oracles(_negative), workspace.round5_cli_journey |
| oracle-diff-and-determinism.log | two --write-oracles runs byte-identical; altered-oracle diff output |
| release-governance-docs.log | `^(governance|docs)\.` regression |
| release-regressions.log | cli/mcp/workspace/album/round5 and core mcp/plan regressions |
| core-release-build.log, core-release-targeted.log | Qt-free core Release build and core.round5_journeys |

Regenerate oracles: see `specs/641-mg-641-round-5-scripted-journeys/quickstart.md`
(`round5_journeys_check tests/fixtures/round5_journeys --write-oracles tests/fixtures/round5_journeys/oracles`).

Results: Release targeted 4/4; governance/docs 107/107; Release regressions (cli/mcp/workspace/album/round5 and core
mcp/plan subsets) 167/167; core-release build exit 0 and core.round5_journeys 1/1. Converge: no gaps (0 findings).
Regressions ran at below-normal priority with ctest -j 8 (owner rule 2026-12-03).
