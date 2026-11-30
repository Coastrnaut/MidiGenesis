# MG-484 Role routing - evidence

Worktree agent run, 2026-11-30, on top of MG-483 (commit 985923a). MG-481 is pending; MG-482..MG-484 were moved
forward as P0 provider-pipeline prerequisites (autocreator.md section 7), and the divergence is recorded in the spec
and plan.

- `red-phase-build.log`: `test_role_routing` failed to compile (C1083, `midigenesis/orchestration/routing.h`
  missing). The routing contract had been drafted in the scratchpad and was copied in only after this red build.
- `configure.log`, `build-release.log`: Release build (/W4 /WX). Debug is not built in worktrees (lead rule of
  2026-11-30).
- `ctest-release-targeted.log`: run after `git merge main` (merge 5146a19). It covers `test_role_routing`,
  `core.provider_routing`, `test_provider_profiles_store` (with the routing round trip) and
  `test_provider_entrypoints` (with the window loading the routing table and `providerProfiles()`, convergence
  T013). It also covers every `test_provider*` suite, the composer-session, orchestration (`test_orch*`), studio,
  key-file, consent, budget, local-compatible, Claude, LLM-client, streaming and hybrid-run suites, and all
  `governance.*` and `docs.*` tests except `governance.round2_audit`: 77/77 passed. `governance.round2_audit` ran on its own
  (`ctest-release-round2-audit.log`) and passes after the merge (main re-gated MG-299). It had failed earlier in the
  MG-482 run for that pre-existing reason.
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: Qt-free core preset, 28/28 core tests,
  including `core.provider_routing` with a routing and dispatch smoke.
- `arch-check.log`, `research-check.log`: the architecture rules stay clean (routing lives in mg_core and constructs
  no provider); source S406 added, and S400 now also informs MG-484.

Scope notes: the orchestration coordinator is not yet rewired to the dispatcher (that belongs to the task DAG,
MG-357+), and there is no editing UI (MG-485+). MainWindow loads and exposes the persisted table. Every provider in the
dispatch tests is a scripted mock keyed by profile, never a real model.
