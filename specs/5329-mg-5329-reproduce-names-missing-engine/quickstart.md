# Quickstart: MG-5329

After a Release build, from the repository root:

```text
ctest --preset agent-ninja-release -R "backlog.r8_049|cli.reproduce|core.export.request_keeps_fields|theme_entry|engine_callers|export_owner|test_studio$"
```

Expected: all pass. `backlog.r8_049.ac02` and `core.export.request_keeps_fields` are red on the test commit.

By hand: export a song, change one engine name in `generation_settings.json` and its hash in `manifest.json`, and run
`midigenesis reproduce generation_settings.json`. The answer names the engine.
