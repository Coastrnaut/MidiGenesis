# Quickstart: checking MG-4363

Prerequisites: a configured `windows-msvc-ninja` tree (re-run the configure: tests/core/CMakeLists.txt gains tests).

1. Build through the build token: targets `mg_core_tests`, `midigenesis_ws`, `midigenesis`.
2. Run through the test token:
   `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^core[.](mg4363[.]|mg4205[.]cut_reply$|r6_studio_song_flow$|r6_studio_song_fallback_announced$)"`
   Expected: all pass. The sweep prints `sweep-send: W writes swept, K runs ended after the send` (K > 0), once for each
   kind of reply: sweep-send, sweep-send-prose, sweep-create, sweep-create-refused and sweep-create-prose.
   Also `-R "^((cli|core)[.]r6_studio_(script|replay)|cli[.]r6_studio_script_kill_census|cli[.]mg4363[.]stdout_closed_pipe$|governance[.]interface_index$)"` (the script
   suites, since studio_script.cpp changed; the closed pipe on Linux and macOS only). The command catalog
   (tests/resources/generated/reference/cli/command-catalog.md) and the interface index are regenerated in the build
   (the output schemas of provider send, song create, run and replay gained fields).
3. Red check on today's code: the same regex at acc3e44409 plus the test commit fails in every core.mg4363.* mode (each
   failing line names its planted fault).
4. Plants: each `[planted: ...]` in tests/cli/studio/song/paid_answer_check.cpp is a patch kept under
   C:/GIT/MidiGenesis-tmp/spec-handover/ (planted-4363-*.patch, 23 of them; planted-4363-refused-text-dropped.patch is for the
   broken-off case of the prose mode, since the merge with MG-4260);
   applying one must turn its mode red. planted-4363-sigpipe.patch turns cli.mg4363.stdout_closed_pipe red (Linux, macOS).
5. By hand (optional): `midigenesis_ws studio provider send --project P --prompt hi --provider mock:<script> --out
   C:/no/such/folder/run.json` ends with exit 3 before any send (`studio budget show` lists no new attempt).
