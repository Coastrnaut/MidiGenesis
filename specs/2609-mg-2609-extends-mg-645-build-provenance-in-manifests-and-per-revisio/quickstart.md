# Quickstart

```powershell
midigenesis_ws studio song replay --project SONG --json      # first_difference is null when every plan replays
midigenesis reproduce EXPORTED\generation_settings.json      # changes in the folder are refused first
midigenesis_ws validate SONG --json                          # auditChain.builds
ctest --preset agent-ninja-release -R "mg_2609|r6_revision_provenance|r6_version_json"
```

Contract: [contracts/build-and-replay.md](contracts/build-and-replay.md).
