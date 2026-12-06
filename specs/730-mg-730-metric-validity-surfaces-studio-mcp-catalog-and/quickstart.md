# Quickstart: MG-730 validation

From the slot root (build token wrapper as in CLAUDE.md):

1. Build: `cmake --build --preset agent-ninja-release`.
2. `ctest --preset agent-ninja-release -R r6_studio_metric_card` → `r6_studio_metric_card: OK (118 metrics ...)`.
3. `ctest --preset agent-ninja-release -R r6_metrics_catalog_validity` → `r6_metrics_catalog_validity_check: OK`.
4. `ctest --preset agent-ninja-release -R r6_metric_tooltip` (offscreen) → pass.
5. Manual: `midigenesis_ws studio metrics card harmony.scale_alignment --json` prints the card document; `studio metrics card` with
   no id exits 2 (`studio.usage.metric_id`); `studio metrics card nope` exits 5 (`studio.validation.unknown_metric`).
6. Regression: `ctest -R "r6_studio_analyze_seeds"`, `r6_studio_catalog`, `test_compare_metrics_panel`, `mcp` interop
   goldens, `core.metric_baseline`.
Expected: offline, no provider contacted, 0 USD.
