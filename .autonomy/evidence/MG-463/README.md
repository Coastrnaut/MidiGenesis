# MG-463 Cost and token view: evidence

Worktree agent run, 2026-12-01, on the branch after merging main (MG-402..406, MG-452..456). Scripted ledger rows only;
no provider was called and no real bill was compared.

| File | What it shows |
|---|---|
| red-phase.log | `core.cost_token_view` failing against the stub: `formatCostMicros(nullopt) == "unknown"` |
| build-release.log | Release build of the worktree, /W4 /WX |
| ctest-release.log | Targeted Release tests: the feature's two tests plus composer, shell, UX capability map and inventory, keyboard, focus, naming, dock and provider-budget regressions |
| core-build-release.log, ctest-core-release.log | Qt-free core Release build and tests |
| source-revision.txt | base commit; the feature's changes are the commit that adds this folder |

Notes:
- The oracle in `cost_token_view_check.cpp` recomputes every charge from the stored rows by the MG-485 data-model rules
  without calling the ledger's helper.
- The panel test runs offscreen; it is not a screen-reader walkthrough and not user research.
- Personal profile paths in logs are replaced by <user-profile>.
