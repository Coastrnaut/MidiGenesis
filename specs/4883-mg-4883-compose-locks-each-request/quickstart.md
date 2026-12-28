# Quickstart: MG-4883

Only stand-ins answer; nothing leaves the computer.

1. Build, through the token, the target `mg_studio_tests` of the preset `agent-ninja-release`.
2. Run: `ctest --preset agent-ninja-release -R "mg4883|mg_4802|mg_4843|song_not_replaced|mg4051|mg4280|provider_entrypoints|streaming_studio|private_routes" -j 8 --timeout 900`.
3. Expected: on a locked song OK sends nothing; after the lock is taken away one request goes out.
4. By hand: lock a track, choose Generate > Compose, tick the AI box and press OK. Read the status line.

Codes and words: [contracts/compose-locks.md](contracts/compose-locks.md).
