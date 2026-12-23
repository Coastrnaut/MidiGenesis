# Quickstart: how to see that private marks work

Only after the build. All steps use a stand-in model; none contacts a provider.

1. Build in a slot through the build token: `cmake --build --preset agent-ninja-release -j 5 --target <targets of the id>`.
2. Look at the list first, an empty list isn't a pass: `ctest --preset agent-ninja-release -N -R "^private\."`.
3. Run it through the test pool: `ctest --preset agent-ninja-release -R "^private\." -j 8 --timeout 900`.
4. By hand, with the canary song (contracts/route-tests.md):
   - `midigenesis_ws studio private add --song SONG --track 7`, then `studio private list --song SONG`: one mark, in plain words.
   - Open the song in the studio: sign on the track, line "Not sent: ..." (stage 1) or "Left out ..." (stage 2) in the tab **AI verbs**.
   - Start `midigenesis_ws_mcp` on the song and call `song.read`: refused (stage 1), or a summary without the track (stage 2).
   - Undo twice, make a branch, merge it, archive and open again: the mark is still listed.
   - `studio private remove --mark pm1` without the confirming word: refused.
5. Songs without marks: the existing tests for requests, files and fingerprints pass without a changed expected value.
