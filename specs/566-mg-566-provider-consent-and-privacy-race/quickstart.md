# Quickstart: MG-566

```powershell
cmake --build --preset windows-msvc-release -j 6 --target test_fault_consent_race
ctest --preset windows-msvc-release -R "test_fault_consent_race|test_consent|test_consent_gate|test_provider_integration_gate|request_journal" -j 6
```

Expected: pass; two MG-566 lines. See [contract](contracts/consent-race-oracle.md).
