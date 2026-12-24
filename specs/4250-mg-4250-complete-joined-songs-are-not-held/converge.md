# Outside converge: MG-4250 (complete joined songs are not held by the bar rule)
Date: 2026-12-24. Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z). Batch: batch-02 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (6)
The new bar count, the twice-written `BAR` line, the `PAT` line cut, the version number and the count of unaccepted joins are reached from `factory run`/`status`/`record from-cell`/`reprove` and the studio, and core.factory_run, core.factory_seam_damage, core.factory_watch, core.factory_reprove and cli.factory_cli_route passed in gate 2. Missing: `factory reprove` names no version for a song a person accepted; the planted-fault proof (SC-003) and research's repeat (SC-005) are outside the gate; FR-010, FR-011 and FR-012 have no test that checks them.

Names. main = src/cli/main.cpp; batch = src/cli/factory_batch_cli.cpp; run.cpp = src/ai/factory/factory_run.cpp; join = src/ai/factory/factory_join.cpp; watch.cpp = src/ai/factory/factory_watch.cpp; cells = src/ai/factory/factory_cells.cpp; reprove.cpp = src/orchestration/factory_reprove.cpp; post = src/cli/factory_post_cli.cpp; guide = docs/cli/README.md; run = tests/core_standalone/factory_run_check.cpp; damage = tests/core_standalone/factory_seam_damage_check.cpp; wt = tests/core_standalone/factory_watch_check.cpp; rp = tests/core_standalone/factory_reprove_check.cpp; route = tests/cli/factory/test_factory_cli_route.cpp.
Join path (JOIN): `midigenesis factory run` main:3701-3706 -> batch:275 runFactoryCommand -> batch:590 fac::runFactory -> run.cpp:785 runFactory -> run.cpp:1309 joinContinued -> join:501 -> join:621 barProblem (and join:582 per reading) -> join:405 barProblem -> join:351 barsWritten. The midigenesis_ws program and the studio run page use the same runFactory.
All tests named below are registered with label tier_gate and Passed in gate 2.

| Item | (a) Caller from a product entry point | (b) Gate test (labels, result) | (c) Promise texts, checked by | Gap |
|---|---|---|---|---|
| FR-001 | JOIN; join:455 and join:463 judge a BAR line only when `seam` is set (a seam line, join:428 and join:469) | core.factory_run (tier_gate, Passed): run:1773 a BAR going back away from the seam is taken | none of its own | none |
| FR-002 | JOIN; join:351 barsWritten reads the pattern with the chart reader; join:466 notes of M/G/S/N/A/drum lines | core.factory_run (tier_gate, Passed): run:1816-1821 (M lines), run:1837-1839 (G, S, N, own metre), run:1856-1871 (drum rows) | none | none |
| FR-003 | JOIN; join:363 `doc.patterns.back().bars` from the program's own chart reader | core.factory_run (tier_gate, Passed): run:1817 (7/8, 28 steps = two bars), run:1838 (metre=, sum, unit=) | none | none |
| FR-004 | JOIN; join:463 "a bar may be missing at the seam before ..." | core.factory_run (tier_gate, Passed): run:1884-1885 (BAR 6 after four bars), run:1844, run:1851 | held note "bar rule 3: a bar may be missing at the seam before BAR 4", checked run:1844 | none |
| FR-005 | JOIN; join:455 "repeats a bar or goes back" | core.factory_run (tier_gate, Passed): run:1890, run:1988-1989 | "repeats a bar or goes back", checked run:1890 | none |
| FR-006 | JOIN; join:433 "the last bar of PAT ... may be missing at the seam" | core.factory_run (tier_gate, Passed): run:1891-1892 (BARS 8, four bars), run:1936 | checked run:1892 | none |
| FR-007 | JOIN; join:638 `j.text = out`, the rule only returns a hold | core.factory_run (tier_gate, Passed): run:1821 `j.text == w.song` | none | none |
| FR-008 | JOIN -> run.cpp:1375 `joined.bar_rule_version`; held note join:407 "bar rule 3: " | core.factory_run (tier_gate, Passed): run:2140, run:2176-2177; cli.factory_cli_route (tier_gate, Passed): route:404 record made by the real command | "bar rule 3:" note, checked run:2177 | none |
| FR-009 | `midigenesis factory record from-cell` src/cli/factory_cli.cpp:331 -> src/orchestration/factory_from_cell.cpp:144 songText -> cells:324-327 (no version: today's words) | core.factory_run (tier_gate, Passed): run:794-796 "not yet accepted by a person"; core.factory_run run:2158-2160 record without a number gets none | "of joined.txt, not yet accepted by a person", checked run:796 | none |
| FR-010 | JOIN runs only on stored replies (run.cpp:1309 after the send); no request-text change | none checks that the request text and its hash are unchanged | none | no test |
| FR-011 | guide:1066-1092 (how bars are counted; "does not show that nothing is missing", guide:1092) | docs.jargon_check (docs,tier_fast,tier_gate, Passed) checks wording only, not these sentences | guide text not checked by any test | no test of the text |
| FR-012 | not a runtime path; tests use made-up songs (run:1800 comment) | none proves the absence of real song text | none | no test (read only) |
| FR-013 | JOIN; join:455-462 twice allowed only bare, nothing between, `before == bar - 1`; join:419-425 twiceProblem (BARS or places) | core.factory_run (tier_gate, Passed): run:1818 (complete twice joined), run:1988-1999 (damaged held), run:2002-2010 (BARS line between) | "stands twice at the seam", checked run:1999 | none |
| FR-014 | completion line watch.cpp:263-270, count watch.cpp:253 from run.cpp:685; printed by `factory run` batch:624, `factory watch` watch.cpp:295, studio src/gui/factory_run_page.cpp:478 and src/gui/factory_ask_view.cpp:275; status field run.cpp:779 `joined_not_accepted` | core.factory_run (tier_gate, Passed): run:2185-2189 before and after acceptance; core.factory_watch (tier_gate, Passed): wt:185 three songs | "N of them was/were joined from several replies and not yet accepted by a person", checked run:2185, wt:185 | none |
| FR-015 | JOIN; join:443 `seam = cutLines.count(n)` at a PAT line; join:391 addCutLines for lines written again | core.factory_run (tier_gate, Passed): run:1888 and run:1894 (held), run:1901 (BAR 1 joined), run:1903-1931 (PAT line again); core.factory_seam_damage (tier_gate, Passed): damage:137-139, damage:256-261 | "bar rule 3: a bar may be missing at the seam before BAR 2 of PAT bassA", checked run:1931 | none |
| FR-016 | status: `midigenesis factory status` batch:440 -> run.cpp:730 runStatus -> run.cpp:684 (record's number) -> run.cpp:754, text batch:476; warnings cells:324-326; re-proof `midigenesis factory reprove` main:3733 -> post:548 -> post:326 -> reprove.cpp:470 barRuleVersionOf (reprove.cpp:437 reads the number from the warning words only) | core.factory_run (tier_gate, Passed): run:2148-2160; cli.factory_cli_route (tier_gate, Passed): route:407, route:821; core.factory_reprove (tier_gate, Passed): rp:176-181 | "(seam judged by the BAR rule, version 3)", checked route:407; "accepted by the BAR rule, version 3, not by a person", checked route:821 | partial: re-proof of a song a person accepted names no version although its record holds one |
| SC-001 | JOIN | core.factory_run (tier_gate, Passed): run:1816-1821 the three shapes joined | none | none |
| SC-002 | JOIN | core.factory_run (tier_gate, Passed): run:1884-1892 and the older damaged cases; core.factory_seam_damage (tier_gate, Passed): damage:137-139 counts | none | none |
| SC-003 | planted faults are not in the code (no MG_PLANT switch in src/ai/factory/factory_join.cpp); runs were by hand, logs in MidiGenesis-tmp | the gate runs only the unplanted build | none | not in the gate |
| SC-004 | as FR-008 and FR-016 | as FR-008 and FR-016 | as FR-016 | partial: as FR-016 (re-proof of a person-accepted song) |
| SC-005 | research's repeat on the 3 real songs with the shared build | none (outside the repository, T013 open) | none | open, not in the gate |
| SC-006 | as FR-013 | core.factory_run (tier_gate, Passed): run:1818, run:1830, run:1988-1999 | none | none |
| SC-007 | as FR-015 | core.factory_run (tier_gate, Passed): run:1888, run:1894, run:1901, run:1903-1936 | none | none |
| SC-008 | as FR-014 | core.factory_run (tier_gate, Passed): run:2185-2189; core.factory_watch (tier_gate, Passed): wt:185 | as FR-014 | none |

## Gaps
- FR-010: no test shows that the request text and its hash are unchanged.
- FR-011: the guide sentences on the bar count are not checked by any test (docs.jargon_check checks wording only).
- FR-012: no check that no real song text is in the repository; reviewed only.
- FR-016 / SC-004: `factory reprove` reads the version only from the "accepted by the BAR rule" warning, so it names none for a song a person accepted.
- SC-003: the planted-fault runs are by hand, not in the gate.
- SC-005: research's repeat on the three real songs is still open.
