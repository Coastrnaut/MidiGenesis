# Quickstart: MG-3538

Deferred to the final test run:

```
ctest --preset windows-msvc-release -R "^(ai.song_layers|core.prompt_kit|test_ai_song_flow|test_brief_panel|test_mcp_resources)$"
```

By hand: `midigenesis studio song create --brief BRIEF.json --layers 24 --until plan --input SONG --json` shows `layers` and, offline, that the built-in plan has fewer.
