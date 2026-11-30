# Quickstart: MG-138
1. `python -I scripts/scope_check.py` → clean, exit 0.
2. `ctest --preset windows-msvc-debug -R "governance.active_scope|test_ai|test_worker_host|test_studio"` → pass.
3. `python -I scripts/baseline_check.py check` → 136/136 unchanged.
4. Legacy: test_ai `legacyNeuralRoutesToFallback` composes with a `neural:*` bass and records the legacy reason.
