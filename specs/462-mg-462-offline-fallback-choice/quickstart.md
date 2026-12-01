# Quickstart: MG-462 Offline fallback choice

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.offline_fallback|test_offline_fallback_panel"
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.offline_fallback
```

Expected: `offline_fallback_check: OK` (offer matrix, listing writes 0 events, agent/system refused, blocked offer
refused until the unknown request is abandoned, task reassigned to `offline` with matching pause resolved, candidate
fingerprint identical, provider mock call count unchanged); `test_offline_fallback_panel` passes (rows, keyboard
choice, status text, accessible names, choice survives close/reopen of the SQLite workspace).
