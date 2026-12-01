# Quickstart: MG-332 CLI bridge

Prerequisites: Release build (`cmake --preset windows-msvc`, `cmake --build --preset windows-msvc-release -j 16`).

```powershell
$ws = "$env:TEMP\mg-demo.mgworkspace"
midigenesis_ws create $ws --title "Demo"
midigenesis_ws info $ws
midigenesis_ws history $ws --limit 5 --json
midigenesis_ws validate $ws
midigenesis_ws export $ws --out demo.mgproj          # refused on a second run without --overwrite
midigenesis demo.mgproj                              # legacy CLI unchanged: analyze demo.mgproj
```

Validation:

```powershell
ctest --preset windows-msvc-release -R "^(workspace\.ws_cli|workspace\.ws_cli_process|governance\.workspace_access|cli\.|mcp\.)" -j 16
```

Expected: all pass; the in-process test shows identical score hashes for the `.mgproj` export, byte-identical database
and lock files after read commands, and exit 5 for the damaged copy; the process test shows exit 7 for writes while
`workspace_lock_holder` holds the project.
