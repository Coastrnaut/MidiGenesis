# Quickstart: MG-340 Request intent journal

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "workspace"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16; ctest --preset windows-msvc-core-debug -R workspace
```

Expected: `workspace_intent_check: OK`; schema check/oracles accept migrations {1, 5} with pinned hashes;
`test_workspace_sqlite` upgrades a v1 database to v5 in place; `test_workspace_crash` shows request-log counts
unchanged by reopen + recovery at all three kill points and refuses every re-dispatch of a dispatched attempt.
See [contracts/intent-journal.md](contracts/intent-journal.md).
