# Quickstart: MG-4196

After a build that holds the branch:

```powershell
ctest --preset agent-ninja-release -R "^core\.album_dup_hints_|album_dup|r6_album_duplicates|album_findings|auto_album" --output-on-failure
```

Expected: the five album_dup_hints cases pass with their planted faults rejected; the guard tests pass with the recorded
report unchanged. Contract: [contracts/album-duplicates-v2.md](contracts/album-duplicates-v2.md).
