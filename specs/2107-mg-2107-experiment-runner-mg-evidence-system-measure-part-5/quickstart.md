# Quickstart: Region Lock panel and studio lock CLI agree (MG-2107)

Prerequisite: Release builds of mg_studio_tests, mg_core_tests and midigenesis_ws (agent-ninja-release).

1. `ctest --preset agent-ninja-release -R "^backlog[.]cap_0492c[.]ac01_region_lock_panel_cli_golden$|^governance[.]r6_cli_parity$|^cli[.]r6_parity_golden$"`;
   expected: all pass (QT_QPA_PLATFORM=offscreen is set by the test).
2. By hand on a scratch song: `midigenesis_ws studio lock add --kind region --scope section --section verse --reason keep
   --input SONG --dry-run --json`; expected: a section-scope lock covering the verse ([contracts/cli.md](contracts/cli.md)).
