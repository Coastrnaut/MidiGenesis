# Quickstart: MG-1235

1. Check `build-tokens/QUIET` is absent; build `agent-ninja-release` through the build token.
2. `ctest --preset agent-ninja-release -R "^ai\.album_bible_arm$"` -> `album_bible_arm_check: OK`.
Expected: planted brief, same seed: 2/2 hashes differ B vs C; 2/2 B requests name the bible id, 0/2 C; a bible holding the
songs' keys and tempos gives equal hashes.
