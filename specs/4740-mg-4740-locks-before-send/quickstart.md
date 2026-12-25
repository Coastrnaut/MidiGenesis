# Quickstart: MG-4740

Only stand-ins answer in these tests; nothing leaves the computer.

1. Build (from the worktree, through the token):
   `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target test_locks_before_send`
   and the core test program.
2. Run: `ctest --preset agent-ninja-release -R "lock_send_check|locks_before_send|proof_e|ai_verbs|context_ai_actions|ai_song_flow" -j 8 --timeout 900` in the same
   wrapper with `-DPOOL=test` before `-P`.
3. Expected: with a lock over the reach, 0 requests, no sent record and a message that names the lock; with a lock elsewhere, 1 request with the bytes of before;
   with a lock set after the preview, 0 requests.
4. By hand: open a song folder, lock a track, open the AI verbs tab, type a sentence, Brief, Write. The line under the text names the track, and Send stays off.

The function, codes and words are in [contracts/locks-before-send.md](contracts/locks-before-send.md); the reach of each request is in [data-model.md](data-model.md).
