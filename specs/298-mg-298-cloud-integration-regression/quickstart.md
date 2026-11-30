# Quickstart: MG-298 validation

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release -R "cloud_regression|core.provider_ops|core.key_accounts|test_key_file|test_consent"
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug
ctest --preset windows-msvc-core-debug -R "core.cloud_regression|core.provider_ops|core.key_accounts|core.mcp_standalone"
```

Expected:
- `core.cloud_regression` prints one line per manifest record, e.g.
  `real  .autonomy/evidence/MG-128/real-run/20261130T190306Z/evidence.json runs[0] declared=real -> ok (local)`,
  the refusal of every mock-labelled-real fixture, and `cloud_regression_check: OK`.
- MG-181 evidence absent on the branch shows `absent (optional)`; after the lead's merge it shows `real` for both
  arms (`claude` remote, `local` local).
- `test_cloud_regression` passes every slot with networking unplugged; its mock evidence record classifies `mock`.
