# Quickstart: MG-172 Provider settings

Prerequisites: configured `windows-msvc` preset (see CLAUDE.md). No network access or real key needed.

```powershell
cmake --build --preset windows-msvc-debug --target test_provider_settings test_provider_panel test_studio
ctest --preset windows-msvc-debug -R "test_provider_settings|test_provider_panel|test_studio|test_claude_messages|test_credentials|test_consent"
cmdkey /list | Select-String "MidiGenesis/test-mg172"   # expect no output (test target removed)
```

Expected:
- fresh settings: provider Offline, empty model, gate reason names offline; no connection.
- migration fixtures: legacy keys mapped, fake key moved/erased (file bytes free of it), future version untouched, second run no change.
- workspace header present only when configured; invalid ids rejected.
- studio: consent denied -> `composeWithProvider` returns -1 and the mock sees 0 connections; allowed -> job done, mock saw the request; second run no prompt.
- source scan: 0 Claude model id literals in `src/` and `include/`.

Real provider validation is MG-181 (owner-run); nothing here contacts a real host.
