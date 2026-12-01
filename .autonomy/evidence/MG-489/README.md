# MG-489 Provider response isolation - evidence

Worktree agent run on 2026-11-30, on top of MG-488 (commit 940becc) and a merge of main (2c312c3). The feature was
moved ahead of MG-485, and the divergence is recorded in the spec and plan.

- `red-phase-build.log`: `test_response_isolation` failed to compile (C1083: `midigenesis/ai/response_isolation.h`
  missing) before the contract existed.
- `configure.log`, `build-release.log`: Release (/W4 /WX), clean.
- `ctest-release-full.log`: the complete Release suite after the merge with main, because isolation now runs in every
  provider chain, 481/481 passed. The first full run (before convergence) failed 4 tests. `test_hybrid_run` and
  `test_provider_smoke` lost their MG-173 repair turn, because a denied malformed structured reply counted as a
  non-repairable provider failure. `requestStructured` now treats an isolation `response.malformed_json` denial as a
  repairable parse failure, and the repair turn says "(empty reply)" instead of quoting the rejected text.
  `research.review_gate` and its negative test failed because the MG-316 review inventory (merged from main) did not
  list S435..S444. The rows were added.
- `build-release-converge.log`, `ctest-release-converge.log`, `converge-test_response_isolation_chain.txt`:
  convergence tasks T010-T011, 8/8 passed, including the repair test, plus 7/7 functions of the chain suite run
  directly.
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: Qt-free core preset, 227/227 passed, including the
  `core.provider_routing` isolation smoke.
- `arch-check.log`, `research-check.log`: the architecture is clean; sources S439..S444 were added, and S441 also
  informs MG-488.

Every fixture is a scripted mock or a synthetic string. No real provider was contacted.
