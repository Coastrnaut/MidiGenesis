# Quickstart: MG-3806

```text
cmake --build --preset agent-ninja-release --target mg_core_tests midigenesis_studio_core
ctest --preset agent-ninja-release -R "^backlog\.r8_360\.ac0(2|4_|7_|9_)"
midigenesis_studio_core studio screen --references tests/fixtures/r6_screen/refs.json --score tests/fixtures/r6_screen/song.mgl --mode combined --json
```

Expected: four tests pass; the command prints `spans`, `within_song_reuse` and `baseline`.
Regression: `core.r6_screen`, `core.screen_*`, `mcp.r6_screen`, `cli.r6_studio_screen`, `cli.r6_studio_export_originality`.

## Fail-check

With a rule taken out, its test must fail. The results are recorded here at implementation.

## Checks run

(filled at implementation)
