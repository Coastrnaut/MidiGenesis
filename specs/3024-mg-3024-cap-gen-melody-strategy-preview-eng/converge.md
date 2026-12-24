# Converge: MG-3024 (2026-12-24)

Code read on feat/group-5-midi-export at 92af56082b: first look by the group 5 agent (step 5); the counting converge is
another agent's. Test results from C:/GIT/MidiGenesis-tmp/group-logs/g5/t2.log (the backlog.mg_3024 cases,
core.strategy_browser, cli.preview_fit passed; cli.preview_response failed at preview_response.cmake:54) and t4.log
(cli.preview_response passed after the fix). Outcome: gaps listed.

Entry point for every row: `midigenesis preview ID --response [--bars N]` or `preview --response-role ROLE [--bars N]`.
Steps: src/cli/main.cpp:3961 (dispatch) -> :3426 cmdPreview -> :3383 previewResponse (refusals :3384-3386, :3396,
:3402, :3403-3407; one strategy :3395-3400; the role list :3409-3420) -> src/generators/strategy_browser.cpp:107
strategyResponse (default run :119, failed default :120-129, settings :142-160, seed :162-176, verdict :98-105) and
:181 strategyResponseJson. validateStrategyResponse (:205) is called by tests only.

| Item | Product path (file:line) | Registered test (assertion file:line) | Result |
|---|---|---|---|
| FR-001 opt-in report for one strategy | main.cpp:3395-3400 | cli.preview_response (tests/cli/CMakeLists.txt:626) preview_response.cmake:17-29; also cli.group5_midi_export_e2e step 4, group5_midi_export_e2e.cmake:58-62 | met |
| FR-002 low, default, high per setting, seeds 2-4, same bars | strategy_browser.cpp:142-176 | backlog.mg_3024.ac01_flat_response_flagged (tests/generators/CMakeLists.txt:37) strategy_response_check.cpp:62-65 (tried values), :94 (one line per setting plus seed) | met |
| FR-003 changed = notes differ from the default run | strategy_browser.cpp:132-141 (fingerprint compare) | same test, :61 (all unchanged for toy_flat), :88-92 (contour_arch names a changed setting) | met |
| FR-004 verdict rule (single value, by design, failed) | strategy_browser.cpp:98-105, :151-153, :165-166 | same test, :71, :73, :75-77 | met |
| FR-005 role list, one line each, id order | main.cpp:3409-3420; findStrategies skips disabled (strategy_browser.cpp:28) | cli.preview_response, preview_response.cmake:54 (count equals `strategies --role lead`), :64 (id order), :74 (verdict equals the single report, 5 entries and contour_arch) | met |
| FR-006 without the options: output, manifest and MIDI unchanged; offline | main.cpp:3426 is the only new branch in cmdPreview | cli.preview_response, preview_response.cmake:98 (no response text), :105 (MIDI sha256 equals BASE_SHA of the earlier build, CMakeLists.txt:629); manifest fields: cli.r6_param_integrity (CMakeLists.txt:1962) r6_param_integrity.cmake:181, not run in the g5 logs | met (manifest compared by fields, not bytes) |
| SC-001 flat test strategy flat, contour_arch responsive naming the setting | toy strategy is test-only; contour_arch via main.cpp:3395 | backlog.mg_3024.ac01_flat_response_flagged, strategy_response_check.cpp:60, :91-92; CLI preview_response.cmake:23 | met (the flat verdict is shown only on a test strategy; the CLI run reports how many built-ins are flat) |
| SC-002 three planted reports rejected | not reached: validateStrategyResponse has no product caller | backlog.mg_3024.ac01_planted (tests/generators/CMakeLists.txt:39) strategy_response_check.cpp:106-117 | gap: the oracle is test-only; the three product plants (spec-handover/planted-MG-3024-*.patch) have no result line yet in plants-results.txt |
| SC-003 lead list under 10 s | main.cpp:3409-3420 | cli.preview_response, preview_response.cmake:42 | met |
| US1/AS1 | as FR-002 and FR-004 | as FR-002 and FR-004 | met |
| US1/AS2 planted report rejected | as SC-002 | as SC-002 | gap: as SC-002 |
| US1/AS3 byte-identical without the request | as FR-006 | as FR-006 | met |
| US2/AS1 verdict equals single report | as FR-005 | preview_response.cmake:74 | met |
| US2/AS2 unknown role refused with the roles | main.cpp:3403-3407 | preview_response.cmake:87-88 | met |
| Edge: no settings, single value | strategy_browser.cpp:151-153 | strategy_response_check.cpp:73, :77 | met |
| Edge: failed line gives unknown | strategy_browser.cpp:135-137 | strategy_response_check.cpp:75 (rule only) | met |
| Edge: default run fails, list keeps the strategy | strategy_browser.cpp:120-129 | preview_response.cmake:54 (the full count; failed in t2.log before the fix) | met indirectly: no assertion reads the "default" failed line |
| Edge: settings and file options refused | main.cpp:3384-3385 | preview_response.cmake:82-86, :92 (no file written) | met |
| Docs | docs/cli/README.md:2850, :2866; usage text main.cpp:301 | none | met |

Stored state: nothing. The report writes no file (preview_response.cmake:32, :92), so no PATH/INPUT/SEES/STORED/KILL/NOT/TEST
block is needed and the kill step of cli.group5_midi_export_e2e does not apply.

Counts: 17 met, 2 gap (SC-002 and US1/AS2, the same gap).
