# Quickstart: validate MG-3616

1. Build `mg_core_tests` (agent-ninja-release, build token, below normal, -j 8).
2. `ctest --preset agent-ninja-release -R "^catalog\.(f09_matrix|f05_defect_regressions)$"`
   Expected: `0 failures, matrix fresh`; `defect regressions: N checks, 0 failures`.
3. After a deliberate catalogue change: `mg_core_tests catalog_verify_tool matrix <repo> --write`, review the diff of
   tests/catalog/verification-matrix.json and commit it with the change.

## Re-verification (2026-12-18, slot-6, feat/mg-3615-3617)

Base: proto/1217 04e217e1b. Release build is clean. Every task T001-T020 was checked against the built code and ticked.
The open convergence items are closed: the status, scope and count code is built, and the committed
tests/catalog/verification-matrix.json is fresh. No regeneration was needed.

Results:
- `catalog.f09_matrix` passes in 3.6 s:
  - `matrix status: verified 293, verified with gaps 0, not executed 0`;
  - 293 ids and 3223 edge runs, of which 329 were refused, 0 threw and 0 were skipped;
  - 0 gaps, 0 failures, and the matrix is fresh.
- `catalog.f05_defect_regressions` passes.
- `catalog.f08_params` passes.

The registry has grown from 292 to 293 ids since the spec was written. Plan predecessors MG-3614 and MG-3615 are still
pending.
