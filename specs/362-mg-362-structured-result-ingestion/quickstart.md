# Quickstart: MG-362 validation

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "test_result_ingestion|test_mcp_role_ingestion|core.result_ingestion"
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.result_ingestion
python -I scripts/research_check.py; python -I scripts/research_review_check.py
```

Expected: every invalid fixture quarantined with the listed code; the valid fixture accepted with a candidate equal to
the oracle; branch heads unchanged; the tool-run test reports one staged proposal and quarantines the lock-breaking run.
All providers are scripted mocks (labelled mock); nothing is sent anywhere.
