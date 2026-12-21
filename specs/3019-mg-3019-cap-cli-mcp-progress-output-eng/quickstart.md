# Quickstart

```powershell
midigenesis_ws compose SONG --progress
midigenesis_ws compose SONG --progress --time-limit 1 --json
ctest --preset agent-ninja-release -R "stage_progress|compose_progress"
```

Expected: a line per event ([contract](contracts/progress.md)); with a limit, deferred stages are named as such.
