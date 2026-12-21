# Quickstart: MG-3827

Build `mg_core_tests` and `midigenesis`, then run:

```text
ctest --preset agent-ninja-release -R "^(mcp\.melody_harmonize|cli\.harmonize)$"
```

Expected: both pass. The new test runs the command and the tool on the same song with three option sets and prints how many
chords and notes were compared. See [contracts/melody-harmonize.md](contracts/melody-harmonize.md).
