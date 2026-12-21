# Quickstart

`midigenesis_ws studio lab seam-table --input tests/cli/studio/analyze_outputs/section_ends.mgl --seeds 1 --mode default --json`
shows PAC at bar 5, undefined at bar 9 and undefined at bar 13. Test: `ctest -R "^(cli\.seam_table_section_ends|c.*\.r7_seam_table)"`.
