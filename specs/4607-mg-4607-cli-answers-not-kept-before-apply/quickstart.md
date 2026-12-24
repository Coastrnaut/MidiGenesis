# Quickstart: check MG-4607

1. Release build of the branch in a build slot; `QT_QPA_PLATFORM=offscreen`; stand-in Claude Code program only.
2. `ctest --preset agent-ninja-release -R "verb_reply_kept|ai_verbs|mg4048|other_song_asks" -j 8`
3. Expected: with transcripts off no file under the test data or project folder holds the planted phrase, before or after Apply; with
   transcripts on the only copy is ciphertext in the workspace transcript table.
4. Plant C:/GIT/MidiGenesis-tmp/spec-handover/planted-4607-answer-file.patch (restore the `.txt` write): the two no-file tests (T003, T004) turn red and no other; the other plants are in spec SC-003 and tasks T019.
