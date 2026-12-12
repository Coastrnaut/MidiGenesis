# Quickstart: MG-1142

From the slot root, through the build token, after a Release build and a reconfigure:
1. `ctest --preset agent-ninja-release -R "^governance\.(r8_repo_check_skip|r6_repo_check_helpers|daw_reaper_reports|daw_ableton_reports|r6_repo_check_batch_parity)$"`
2. Expect: r8_repo_check_skip and helpers pass; on a slot without `.autonomy/evidence/MG-104`/`MG-295` both DAW tests
   are reported "Not Run" (skipped), never Passed.
