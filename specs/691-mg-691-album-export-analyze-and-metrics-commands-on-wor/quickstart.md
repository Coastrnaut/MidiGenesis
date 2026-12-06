# Quickstart: MG-691

Build (slot root): the agent Ninja Release build. Then:

```text
midigenesis_ws create P --title demo
midigenesis_ws studio do import ... (or `midigenesis_ws import`)   # put a song in P
midigenesis_ws studio export --project P --format mid --out OUT --json
midigenesis_ws studio analyze --all --project P --json             # every registered metric, null = unknown
midigenesis_ws studio analyze --all --input tests/fixtures/r6/main/songs/main-01.mgl --seeds 1,2 --json
midigenesis_ws studio album create --project P --title Demo --keys "C major" --json
midigenesis_ws studio album add-track --project P --mgl tests/fixtures/r6/main/songs/main-01.mgl --id one --json
midigenesis_ws studio album check --project P --json                # palette + order, outcome pass|fail
midigenesis_ws studio album export --project P --out OUT2 --json
```

Tests: `ctest --preset agent-ninja-release -R "^(core\.r6_studio_album|core\.r6_studio_export_manifest|cli\.r6_studio_analyze)"`.
See [contracts/album-export-analyze.md](contracts/album-export-analyze.md) and [data-model.md](data-model.md).
