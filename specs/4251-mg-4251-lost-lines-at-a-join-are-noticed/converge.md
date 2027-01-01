# Outside converge: MG-4251
Date: 2026-12-24. Commit: fc642405e1. Batch: batch-03 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: converged
Skill result: converged (tasks.md unchanged; its own Phase 7 Convergence, T020..T023, and the author's converge table in tasks.md stay)

Chains used below:
- CLI `midigenesis factory run|plan|ask|consent|accept-join|post`: src/cli/factory_batch_cli.cpp:590 `fac::runFactory`
  (also the studio pages src/gui/factory_run_page.cpp:453, src/gui/factory_ask_view.cpp:251) -> per cell
  src/ai/factory/factory_run.cpp:1309 `joinContinued` -> :1330 `joinSigns` (src/ai/factory/factory_join.cpp:768, part
  checks `partSigns` :710) -> record `joined.checks` and note :1333-1338 ("no sign of a lost line was found; some losses
  cannot be seen from the text alone", "not checked: ...") -> hold when the arm names the check :1333, :1362.
- Plan setting: arm `join_checks` read src/ai/factory/factory_spec.cpp:89-98 (refusals :90-93), names
  include/midigenesis/ai/factory.h:168; shown in plan/ask/consent factory_batch_cli.cpp:109-111, :155, :350, :598.
- Accept: `factory accept-join` factory_batch_cli.cpp:362-371 -> src/ai/factory/factory_cells.cpp:297 (signs kept);
  warnings factory_cells.cpp:358-360.

Gate tests (tier_gate, Passed in gate 2): core.factory_run (tests/core_standalone/factory_run_check.cpp, MG-4251 blocks
:1302, :2013, :2192), cli.factory_cli_route (tests/cli/factory/test_factory_cli_route.cpp:913-940), core.factory_interleave,
core.factory_seam_damage, cli.factory_from_cell.

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | factory_run.cpp:1330 -> factory_join.cpp:768 | yes | core.factory_run (:2013 block, one song per check) (tier_gate) | Passed | check names in the record | core.factory_run | - |
| FR-002 | factory_join.cpp `partSigns` (part_length) | yes | core.factory_run (sign and near misses, :2013 block) | Passed | "join check part_length, line N" | cli.factory_cli_route (:926) | - |
| FR-003 | factory_join.cpp (unplaced_part) | yes | core.factory_run | Passed | sign sentence | core.factory_run | - |
| FR-004 | factory_join.cpp (drum_rows) | yes | core.factory_run | Passed | sign sentence | core.factory_run | - |
| FR-005 | factory_join.cpp (empty_bar) | yes | core.factory_run | Passed | sign sentence | core.factory_run | - |
| FR-006 | factory_join.cpp (line_twice; M/G/S/A/BAR left out) | yes | core.factory_run (sign, near misses, equal M lines) | Passed | sign sentence | core.factory_run | - |
| FR-007 | factory_run.cpp:1333-1338 (`version`, `checked`, `signs`) | yes | core.factory_run (:2192 block) | Passed | note text above | core.factory_run | - |
| FR-008 | factory_cells.cpp:358-360 (warnings on import/build/show) | yes | core.factory_run; cli.factory_cli_route (`factory post` stderr "warning: join check part_length, line 5", :936) | Passed | "warning: join check ..." | cli.factory_cli_route | - |
| FR-009 | factory_spec.cpp:89-98; plan/consent factory_batch_cli.cpp:109-111, :155, :350, :598 | yes | core.factory_run (:1302 block); cli.factory_cli_route (plan shows "join checks that hold a song: part_length, drum_rows", :915) | Passed | "join checks that hold a song: ..." | cli.factory_cli_route | - |
| FR-010 | factory_run.cpp:1362 (held, joined-held.txt, no resend) | yes | core.factory_run (:2192 block) | Passed | "held: a line may be missing or doubled at the cut (join check part_length ..." | cli.factory_cli_route (:931) | - |
| FR-011 | `factory accept-join` factory_batch_cli.cpp:362 -> factory_cells.cpp:297 | yes | core.factory_run; cli.factory_cli_route ("accepted by Person" beside the warning, :936-938) | Passed | as FR-008 | cli.factory_cli_route | - |
| FR-012 | factory_run.cpp:1329 (only songs joined from several answers) | yes | core.factory_run (one piece, last answer alone: no `checks`) | Passed | n/a | n/a | - |
| FR-013 | note factory_run.cpp:1337; guide docs/cli/README.md:1130-1132 | yes | core.factory_run (the words of a song without signs; no "complete"); guide by reading (docs) | Passed | "no sign of a lost line was found; some losses cannot be seen from the text alone"; guide "No sign doesn't mean that nothing is missing ..." | core.factory_run, cli.factory_cli_route (:940); guide not tested (docs) | - |
| FR-014 | `joinSigns` takes the join read only, factory_join.cpp:768 | yes | core.factory_run (text and reading equal with and without the setting) | Passed | n/a | n/a | - |
| FR-015 | factory_spec.cpp:89 (no field: nothing holds) | yes | core.factory_run ("setting none" cases; planted fault T024 recorded outside the gate) | Passed | guide docs/cli/README.md:1124 "By default a sign holds nothing" | by reading (docs) | - (the research repeat is SC-006) |
| FR-016 | factory_spec.cpp:90-98 | yes | core.factory_run (refused settings, :1302 block) | Passed | "join_checks needs \"allow_continuation\": true: ..." and the order rule :90 | core.factory_run | - |
| FR-017 | dialect choice in `joinSigns`, factory_join.cpp:768-780 | yes | core.factory_run (mixed run, industrial-only chart, "not checked") | Passed | "not checked: the text does not read as a chart" | core.factory_run | - |
| SC-001 | as FR-002..FR-006 | yes | core.factory_run | Passed | n/a | n/a | - |
| SC-002 | test requirement (planted switches) | n/a (test) | planted runs recorded outside the gate (planted-4251-switches-2.patch); the gate runs the unplanted cases | Passed | n/a | n/a | - |
| SC-003 | as FR-009/FR-010 | yes | core.factory_run (five held with all five; each taken when left out) | Passed | n/a | n/a | - |
| SC-004 | older joins without the setting | yes | core.factory_run, core.factory_interleave, core.factory_seam_damage | Passed | n/a | n/a | - |
| SC-005 | as FR-011 | yes | core.factory_run; cli.factory_cli_route (filed text = shown text, its sha) | Passed | n/a | n/a | - |
| SC-006 | research's repeat with the finished build, outside the repository | n/a (process, research; the spec keeps it open until research reports) | none | n/a | n/a | n/a | - |

## Gaps
None. Open by design and not counted: SC-006 / T019 (research's repeat on real joins; since 2026-12-31 carried by MG-5384) and T014 (a reader's judgement of the
guide). The studio shows the same warnings through factory_cells.cpp:358-360 but has no test of its own for a sign.
