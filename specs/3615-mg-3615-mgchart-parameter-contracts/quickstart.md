# Quickstart: validate MG-3615

From a configured slot (agent-ninja presets, build token, below-normal priority, see CLAUDE.md):

1. Build: `cmake --build --preset agent-ninja-release --target mg_core_tests`
2. Run: `ctest --preset agent-ninja-release -R "^catalog\.(f08_params|f10_metadata)$"`
   Expected: `params: contracts agree across interfaces`, `0 problems, snapshot fresh and compatible`.
3. Full case table: `mg_core_tests catalog_verify_tool params out.tsv` (one row per case and policy probe).
4. After a deliberate parameter or unit change: `mg_core_tests catalog_verify_tool params - <repo> --write`, review the
   diff of tests/catalog/parameter-contracts.tsv, commit it with the change.

## Re-verification (2026-12-18, slot-6, feat/mg-3615-3617)

Base: proto/1217 04e217e1b. Release build is clean. Every task T001-T021 was checked against the built code and ticked.
The open convergence items are closed: the effect-table code is built, and the committed
tests/catalog/parameter-contracts.tsv is fresh. No regeneration was needed.

Results:
- `catalog.f08_params` passes:
  - 1782 strategy cases, 0 disagreements, 98 documented fraction divergences (MG-621);
  - 101 policy cases, 0 disagreements, 16 semantic refusals, 0 scratch copies touched before refusal;
  - the effect table is fresh and deterministic across two derivations.
- `catalog.f10_metadata` passes with 0 unspecified units.

Counts have grown since the spec was written. Later catalogue work (MG-1545, MG-3645) added strategies and in-place
rows, so the table now has 211 rows over 110 ids instead of the 177 parameters in SC-001. The rule is unchanged:
one row per parameter. Generator output and tests/catalog/fixtures.json are untouched by this branch.

Plan predecessors MG-3612 and MG-3613 are still pending on main, so a pass record needs them first or a divergence
note.
