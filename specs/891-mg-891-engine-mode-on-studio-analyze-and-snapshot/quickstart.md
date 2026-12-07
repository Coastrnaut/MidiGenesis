# Quickstart: MG-891

From the slot root, through the build token (see CLAUDE.md slot rules):

1. Build: `cmake --build --preset agent-ninja-release`.
2. Run `ctest --preset agent-ninja-release -R "^(governance\.r6_seam_contract_frozen|cli\.r6_seam_metrics_in_analyze|cli\.r6_studio_analyze_seams_block)$"`.
   Expected: all pass. The seams-block log lists the 24 R6-004 songs, each `byte-equal`, then
   `r6_studio_analyze_seams_block: OK (24 songs)`.
3. After MG-760 is on main: run `ctest ... -R "^cli\.r6_studio_analyze_engine_mode$"`. Expected:
   `r6_studio_analyze_engine_mode: OK`. The log names only the hand-built plan in its work directory.
4. Manual: `midigenesis_ws studio analyze --all --input song.mid --json` has `seams.schema` = `mg.seam_report/2`.
   Without `--all` there is no `seams` key.
