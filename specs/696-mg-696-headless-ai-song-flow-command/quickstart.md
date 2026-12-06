# Quickstart: MG-696

1. Build `agent-ninja-release` through the build token.
2. `midigenesis_ws studio song create --brief tests/cli/studio/song/briefs/main-01.json --until plan --input
   tests/fixtures/r6/main/songs/main-01.mgl --json` -> exit 0, `result.plan.source` offline, `fallback.used` false.
3. With `--provider mock:tests/cli/studio/provider/fixtures/timeout.mock.json` after consent and budget -> exit 10,
   `fallback.used` false; add `--fallback offline` -> exit 0, `fallback.used` true.
4. `ctest --preset agent-ninja-release -R "r6_studio_song"` -> 3 tests pass.
