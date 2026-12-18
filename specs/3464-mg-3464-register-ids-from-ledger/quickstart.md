# Quickstart: MG-3464

1. `cmake --build --preset agent-ninja-release --target mg_repo_check` compiles without a warning.
2. In the full test run: `governance.research_register` passes, and its output holds the unchanged line
   `research register: OK: ... 165/165 features covered`.
3. By hand: add MG-1140 to the `informs` list of a source and to the feature map; `mg_repo_check research-register` passes.
   Do the same with MG-995; it fails and names MG-995.

## Evidence of the deferred run (T010)

2026-12-18, Windows Release, slot-7 (branch feat/mg-3434-3465-tooling from main 6e8dba723; the code landed on main earlier):

governance.research_register was retired by Phase 2 D3 (cf1b87619f), so it is no longer a CTest. The check was run directly: `mg_repo_check research-register --self-test` -> `research register selftest: 48/48 cases passed`, exit 0; on the repository -> `OK: 652 sources, 165/165 features covered (140 by source, 25 by rationale)`, exit 0 (the same verdict as before, AC-3). Log: MidiGenesis-tmp/f-programme/slot7-direct17.log.
