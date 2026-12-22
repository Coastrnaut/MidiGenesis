# Quickstart: MG-2720

Build: `cmake --build --preset agent-ninja-release --target midigenesis_ws midigenesis_studio_core mg_core_tests` (through the build token).

Run:
```
midigenesis_ws import tests/fixtures/r6/main/songs/main-01.mgl --into p --json
midigenesis_ws studio auto revise --project p --plan tests/fixtures/r6/main/songs/main-01.mgl \
    --constraint tests/r6/autonomy/cli/revise/max-pitch.json --arm located-repair --rounds 4 --json
```
Expected: exit 0, `result.branch` `auto/revise-1`, `result.record.rounds` 4 entries, main unchanged.

Tests: `ctest --preset agent-ninja-release -R "^backlog\.r8_447\.|^cli\.r6_auto_|^orch.*revision"`.
Planted fault: remove the `auto revise` row; ac01 fails (unknown command, exit 2) and ac02 still passes its matrix only
for the remaining commands.
