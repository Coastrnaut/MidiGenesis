# Converge MG-3382
Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-05 (outside converge, decision 446, dialogue A, A3; 5b)
Outcome: converged
Reader: outside converge reader, batch 05

(This replaces the earlier from-reading converge of 2026-12-23, which listed code and tests before anything was built;
that text stays in Git history.)

Entry point: `midigenesis_ws studio screen --references REFS.json --score FILE --mode combined [--threshold X]`:
src/cli/studio/studio_screen.cpp:238 CommandRow "screen" -> :133 cmdScreen -> :141 screenModeFromName -> :159
`analysis::originalityScreenJson` -> src/analysis/originality_screen.cpp:756 -> :527 `combined` -> :715-723 (global value per
reference from the match rows, then `localSummaryEntry` per source in source order into `local_summary`) -> :229-249
localSummaryEntry (status rule, global, maximum_run, places, total, places_listed, places_dropped) -> :216-226
localStatement (the plain-English line). Per-reference passage counts: src/analysis/originality_spans.cpp:379-396.
Gate tests (all tier_gate in ctest-fc64-names.tsv, all Passed in test-product.log): core.screen_local_summary (#4989;
tests/core_standalone/screen_modes_check.cpp:951-1040, case local_summary, registered tests/screen_modes_core.cmake:6-10),
cli.screen_local_summary (#4992; tests/core_standalone/screen_labels_cli_check.cpp:107-130, runs `studio screen` through
the built-in command registry on song files, registered tests/screen_modes_core.cmake:15-21), core.r6_screen (#4979),
mcp.r6_screen (#4980), cli.r6_studio_screen (#3196), governance.r6_studio_catalog_docs (#3400).

| ID | Entry-point caller (file:line chain) | Gate test (labels, result) | User-facing promise text (checked by) | Gap |
|----|----|----|----|----|
| FR-001 | chain above, originality_screen.cpp:720-723 (one entry per source, source order) | core.screen_local_summary (tier_gate, Passed; size 2, order checked), cli.screen_local_summary (Passed) | - | none |
| FR-002 | originality_screen.cpp:229-241 (global = largest row overlap, 0 with "no top-line rows"; threshold value and status; four-way status) | core.screen_local_summary (Passed; local_under_global, no_local_match, global_and_local, global_only; uncalibrated), cli.screen_local_summary (Passed; caller_set with --threshold 0.05) | "no top-line rows" checked by core.screen_local_summary | none |
| FR-003 | originality_screen.cpp:242-247; originality_spans.cpp:379-396 (longest by MG-3806 order, places before the cap, shared 64 cap) | core.screen_local_summary (Passed; maximum run 8 at bars [5,6] both songs; notes_changed 3; 40+40 places with 40/24 listed and 16 dropped; tie takes the first, [1,2]) | - | none |
| FR-004 | originality_screen.cpp:216-226 | core.screen_local_summary (Passed; all four statements, "1 place" and "8 places", changed-notes wording), cli.screen_local_summary (Passed) | "local match under the global threshold: longest N notes (B beats) in P places, T notes in all" and the other three lines, checked word for word by both tests | none |
| FR-005 | originality_screen.cpp:716 `hit = spans.hit()` unchanged; summary added beside it | core.screen_local_summary (Passed; outcome "clear" for the global_only fixture) | - | none |
| FR-006 | only the `combined` branch (originality_screen.cpp:715) adds the key; top/all_voice, score.screen and the bundle's originality_screen.json take the other branches | core.screen_local_summary (Passed; no local_summary in top and all_voice), cli.screen_local_summary (Passed; default mode has none), core.r6_screen, mcp.r6_screen, cli.r6_studio_screen (Passed; stored top-mode goldens) | - | none |
| FR-008 | studio_screen.cpp:189 and :201 (output description names combined and local_summary); docs/cli/README.md:4708 | governance.r6_studio_catalog_docs (tier_gate, Passed) | README sentence on `result.local_summary`: catalog-docs check | none |
| FR-007 | read-only, no clock or network in the change; determinism | core.screen_local_summary (Passed; a rerun dumps byte-identical, test :973) | - | none |
| SC-001 | as FR-003 | core.screen_local_summary (Passed) | - | none |
| SC-002 | as FR-003 | core.screen_local_summary (Passed; (8, 8, 64) and (64, 1, 64); "total only" fails at test :1023) | - | none |
| SC-003 | as FR-003 | core.screen_local_summary (Passed; 0.8 lengths: 1 place, 8 notes, 8 beats) | - | none |
| SC-005 | as FR-002 | core.screen_local_summary (Passed) | - | none |
| SC-006 | `studio screen --mode combined` on .mgproj files (chain above) | cli.screen_local_summary (Passed; one changed note: "longest 15 equal notes with 1 changed between them ...") | statement checked word for word | none |
| SC-004 | as FR-006 | core.r6_screen, mcp.r6_screen, cli.r6_studio_screen (Passed) | - | none |
| SC-007 | as FR-008 | governance.r6_studio_catalog_docs (Passed) | - | none |

## Gaps
None
