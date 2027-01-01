# Quickstart: checking MG-4447

From the slot root (Git Bash), with Qt's bin folder on PATH and `MG_JOB_RUNNER` set as for the other slot builds:

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests test_verb_reply_kept`
2. Rule: `ctest --preset agent-ninja-release -R "^core\.chart_project$"` (through the test token). Expected:
   `chart_project_check: OK`.
3. Person's way: `ctest --preset agent-ninja-release -R "verb_reply_kept"`. The MG-4447 cases:
   - `writeInAnAiSong` (both routes): the song is on the draft line, there is one send, and main is unchanged byte for
     byte. Apply makes one version; Discard leaves main.
   - `writeAndRepairInAnAiSong` (both routes): Write and one repair.
   - `writeThatCannotBeStoredSendsNothing`: locked material and a foreign line give Send off, the reason, and 0 starts and
     0 requests.
   - `emptySongWritesAsToday`.
4. Planted faults (patches outside the repository, see converge.md): each one makes at least one of these fail.

Logs stay outside the repository.
