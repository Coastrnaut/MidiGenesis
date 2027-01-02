# Quickstart: MG-4271

Prerequisites: a configured windows-msvc-ninja tree in the worktree.

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests`
2. Test: `cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -R "^backlog\.mg_4271\.|^ai\.plan_edit_|^core\.plan_editing$|^ai\.brief_key_text$" -j 8 --timeout 900`
   Expected: every test passes; each mg_4271 mode prints `mg4271_plan_report_keys_check acNN: OK`.
3. Plant: `git apply C:/GIT/MidiGenesis-tmp/w-2715/plant-4271-words-compare.diff`, build as in 1, run `^backlog\.mg_4271\.ac01$`:
   expected red with `"E" and E major: kept, got changed`; then `git apply -R` the same file and rebuild.
