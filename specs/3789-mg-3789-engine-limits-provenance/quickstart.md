# Quickstart

1. Build `midigenesis` and `mg_core_tests`.
2. `midigenesis catalog af_rondo` shows the lines of [the contract](contracts/catalog-limits.md).
3. `ctest -R "^(core\.engine_(limits_contexts|substitution_filled|robustness)|catalog\.engine_limits|cli\.catalog_describe_limits|ai\.prompt_kit_ranges)$"`: all pass.
4. Renew the page after an engine change: `mg_core_tests catalog_tool limits-report <repo root>`.
