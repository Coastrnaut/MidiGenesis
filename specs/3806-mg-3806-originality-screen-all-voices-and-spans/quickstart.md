# Quickstart: MG-3806

```text
cmake --build --preset agent-ninja-release --target mg_core_tests midigenesis_studio_core
ctest --preset agent-ninja-release -R "^backlog\.r8_360\.ac0(2|4_|7_|9_)"
midigenesis_studio_core studio screen --references tests/fixtures/r6_screen/refs.json --score tests/fixtures/r6_screen/song.mgl --mode combined --json
```

Expected: four tests pass; the command prints `spans`, `within_song_reuse` and `baseline`.
Regression: `core.r6_screen`, `core.screen_*`, `mcp.r6_screen`, `cli.r6_studio_screen`, `cli.r6_studio_export_originality`.

## Fail-check

2026-12-21. One rule was taken out at a time per test, the test was seen to fail, and the source was restored.

| Rule taken out | Test that failed | Its message |
|---|---|---|
| the baseline in the exported file | ac02 | the file does not contain `baseline` |
| the minimum of 8 notes | ac04 | the excerpt of seven notes is a hit |
| the place in the reference (the song's place shown twice) | ac07, ac04 | the bars of the reference are wrong |
| reuse within the song kept apart from hits | ac07 | the song is a hit against an unrelated reference |
| the merged lines of all tracks | ac09 | the copy over two tracks has no span |

## Checks run

2026-12-21, Release, Windows: 111 of 113 tests of the touched areas pass, the four tests among them.
The other two, `governance.r6_studio_action_audit` and `governance.r6_cli_parity`, report stale generated views, which are
written again after the merge.
Speed: a made-up song of 5000 notes on 5 tracks against another one of 5000 notes takes 0.46 s (target: under 5 s).
Limit seen in that run: two made-up songs of 5000 notes that share nothing on purpose still have 87 passages above the
minimum, so the outcome is a hit. In long songs a hit has to be read by its places, not by the outcome alone.
