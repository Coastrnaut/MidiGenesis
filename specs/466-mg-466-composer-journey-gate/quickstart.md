# Quickstart: MG-466 Composer journey gate

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R test_composer_journey
```

Expected: the test passes and writes `build/windows-msvc/artifacts/composer-journey/report.json` with six passed steps,
an identical fingerprint across close/reopen, `network_requests: 0`, real API and listening `owner-pending`, and the
divergence list. Contract of the steps: [plan.md](plan.md); fingerprint fields: [data-model.md](data-model.md).
