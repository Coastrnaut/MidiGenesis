# Quickstart: check the feature

```powershell
ctest --preset agent-ninja-release -R "^(core\.harmony\.harmonize_(melody|key_change)|cli\.harmonize|mcp\.melody_harmonize)$"
```

Expected: four tests pass. By hand: `midigenesis harmonize SONG.mgproj --melody LEAD --out OUT.mgproj` on a song with a key change
prints the line of [the contract](contracts/harmonize-keys.md).
