# Quickstart (MG-2870)

Build `mg_qt_tests` (or the target of the new check) and `midigenesis_ws`; run `ctest -R "^cli\.(studio_song_launch|r6_studio_song)$"`.
Expected: both pass; nothing is sent (mock scripts only).

## Results 2026-12-21 (slot 5, Windows, Release, agent-ninja-release)

- Passed: cli.studio_song_launch, cli.r6_studio_song; interface index check 0 defects; test honesty OK. Mock scripts only; nothing sent.
