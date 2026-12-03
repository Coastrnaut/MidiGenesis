# Quickstart: MG-642

Build Release, then (mocks only):

```powershell
ctest --preset windows-msvc-release -R "test_real_song_production|test_real_validation_connect"
```

Dry run against the shared ledger (no provider, no key read):

```powershell
build\windows-msvc\tests\Release\mg_qt_tests.exe real_validation production --dry-run yes --out out\mg642-dry --work out\mg642-work --spend-file .autonomy\evidence\real-runs-20261201\spend.jsonl
```

Expected: the stage table with worst cases, the stop line and `verdict accepted`. The real run command and the
evidence to commit are in docs/round5/mg642-real-run.md (lead only).
