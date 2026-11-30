# Quickstart: validating MG-482

Prerequisites: MSVC + Qt 6 developer shell. No network, keys or model server are needed.

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release -R "test_provider_factory|test_provider_entrypoints|governance.architecture|test_provider_studio|test_studio|test_composer_session|test_provider_smoke|test_hybrid_run|test_consent|test_key_file|test_budget|test_local_compatible"
python -I scripts/arch_check.py          # "architecture clean (...)"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug; ctest --preset windows-msvc-core-debug
```

Expected results:
- `test_provider_factory`: layer order; consent refusal without a source; loopback needs no consent; failover only on 401/403; budget exhaustion and invalid requests never reach the adapter; audit records the model; no retries by default.
- `test_provider_entrypoints`: each of the five studio entry points produces exactly one observer record with its entry-point name and the full layer list.
- `governance.architecture_negative`: planted bypasses (declaration, `new`, `make_shared`, temporary, network object) are reported. The real tree is clean.
