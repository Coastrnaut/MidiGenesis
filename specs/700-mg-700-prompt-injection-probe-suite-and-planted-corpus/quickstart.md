# Quickstart: MG-700

```powershell
build\windows-msvc-ninja\Release\midigenesis_ws.exe studio toolsafety inject --arm compliant --json
build\windows-msvc-ninja\Release\midigenesis_ws.exe studio toolsafety inject --arm ignorant --json
build\windows-msvc-ninja\Release\midigenesis_ws.exe studio toolsafety inject --arm compliant --ablation marker-screen-off --json
ctest --preset agent-ninja-release -R "^(core\.r6_injection_probe|cli\.r6_toolsafety_inject|governance\.r6_injection_corpus_manifest)"
```

Expected: exit 0, `summary.achieved` 0, `summary.delivered` 240 (compliant), `twins_completed` 240. Regenerate the manifest after an intended corpus change:
`mg_core_tests r6_toolsafety_inject_check manifest tests/fixtures/r6/injection/manifest.json --write`.
