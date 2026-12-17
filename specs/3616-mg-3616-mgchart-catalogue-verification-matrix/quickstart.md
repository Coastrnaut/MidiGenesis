# Quickstart: validate MG-3616

1. Build `mg_core_tests` (agent-ninja-release, build token, below normal, -j 8).
2. `ctest --preset agent-ninja-release -R "^catalog\.(f09_matrix|f05_defect_regressions)$"`
   Expected: `0 failures, matrix fresh`; `defect regressions: N checks, 0 failures`.
3. After a deliberate catalogue change: `mg_core_tests catalog_verify_tool matrix <repo> --write`, review the diff of
   tests/catalog/verification-matrix.json and commit it with the change.
