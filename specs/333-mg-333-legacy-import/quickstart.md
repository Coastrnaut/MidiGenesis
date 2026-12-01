# Quickstart: MG-333 Legacy import

```powershell
midigenesis_ws import song.mgproj --into song.mgworkspace --journal recovery.mgj --json
midigenesis_ws history song.mgworkspace --branch recovered-journal
midigenesis_ws export song.mgworkspace --out roundtrip.mgproj   # byte-identical for a canonical v1 project
```

Validation:

```powershell
ctest --preset windows-msvc-release -R "^(core\.workspace_legacy_import_standalone|test_ws_cli|workspace\.ws_cli_process)$" -j 16
ctest --preset windows-msvc-core-debug -R "^core\.workspace_legacy_import_standalone$"
```

Expected: hash equality for every format, unchanged sources, reported dropped fields, recovery branch, and no files
left after a refused import.
