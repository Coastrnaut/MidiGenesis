# Data Model: MG-1453
- **ReorderRequest**: `permutation` (vector<int>, size = section count, each index once, not identity).
- **ReorderCandidate**: `branch` ("reorder/<n>"), `revision`, `permutation`, `inverse`, `summary` (sections before/after, notices from MG-437, e.g. tempo stays in place), `plan` ("permuted" | "no plan").
- Errors: `cand.reorder.permutation`, `cand.reorder.identity`, `cand.reorder.plan`, plus MG-437 `section.*` refusals; on any error nothing is stored.
