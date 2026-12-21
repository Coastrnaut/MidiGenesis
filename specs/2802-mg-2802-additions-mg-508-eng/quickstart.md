# Quickstart

```powershell
midigenesis_ws studio song lineage --project SONG --track 1 --bars 1-4 --notes --json
ctest --preset agent-ninja-release -R "mg_2802|selective_acceptance|mg_3048"
```

Expected: one entry per note ([contract](contracts/note-origins.md)); accepted notes name their candidate.
