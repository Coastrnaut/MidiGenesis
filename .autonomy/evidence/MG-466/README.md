# MG-466 Composer journey gate: evidence

Worktree agent run, 2026-12-01, on the branch after merging main (MG-387..391, MG-402..406, MG-447..461). Offline engines
and scripted ledger rows only: no provider object was constructed and no request was sent. The real API check of the
composer journey and listening are owner-pending.

| File | What it shows |
|---|---|
| red-phase.log | the first runs of the gate during development and what they exposed |
| build-release.log | Release build, /W4 /WX |
| build-release-final.log | final incremental Release build |
| ctest-release.log | 189/189: the gate, every MG-447..465 composer suite, the workspace store and ledger suites touched by the new store query, orchestration, UX, governance, docs |
| core-build-release.log, ctest-core-release.log, ctest-core-release-rerun.log | Qt-free core Release: 396/398, the two research-review checks failing because S830..S833 were missing from the Round 3 review inventory (since MG-462); after adding them, 8/8 research checks pass |
| report.json | the gate's own report: six steps, close/reopen fingerprint, mock statement, owner-pending real checks, divergences |
| source-revision.txt | base commit; the feature's changes are the commit that adds this folder |

Divergences (also in report.json):
- MG-447 brief to MG-452 plan draft mapping is not wired; the journey saves the brief and drafts with the MG-375
  offline full-song workflow; the brief itself is written and saved through the Brief tab (MG-447 panel).
- MG-451 plan card does not open the plan editor; both are AI composer tabs (MG-465).
- MG-454 approval inbox does not use RunPolicyService::stage; the inbox panel constructs over the reopened song, and the
  draft approval goes through the document's stored-candidate approval.
- Composer panels are AI composer tabs, not separate View-menu commands (keyboard table unchanged).
- Provider ingestion does not yet record the MG-455 rationale or link audit rows to candidates; not exercised.
- Personal profile paths in logs are replaced by <user-profile>.

Code changes made by the gate (both found while building the journey):
- `orchestration/coordinator.h`: the legacy constant `kMaxParallelWorkers` (4) clashed with the MG-373 constant of the
  same name in `parallel_roles.h` (16), so studio code could not use the full-song workflow; renamed
  `kMaxCoordinatorWorkers`; `orchestration_headers_check` now includes both headers.
- `StoreReader::sessionBudgets()` (memory and SQLite stores): the MG-463 cost view could list a budget period only when an
  audit row or renewal named it; stored session budgets are now listed directly.
