# Quickstart: MG-697

1. Build Release (slot preset `agent-ninja-release`).
2. `midigenesis_ws studio run --script tests/cli/studio/script/census/main-01.jsonl --atomic --transcript OUT/t.jsonl
   --input tests/fixtures/r6/main/songs/main-01.mgl --seed 7 --clock 2026-01-01T00:00:00Z --json` -> exit 0, outcome
   `committed`.
3. `midigenesis_ws studio replay --transcript OUT/t.jsonl --input tests/fixtures/r6/main/songs/main-01.mgl --seed 7
   --clock 2026-01-01T00:00:00Z --json` -> outcome `identical`, identity_rate 1.
4. `ctest --preset agent-ninja-release -R "^(core\.r6_studio_script_atomic|core\.r6_studio_script_refs|cli\.r6_studio_script|cli\.r6_studio_replay|cli\.r6_studio_script_kill_census)$"`
   -> 5 tests pass.
