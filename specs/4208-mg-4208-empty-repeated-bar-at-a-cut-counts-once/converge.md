# Outside converge: MG-4208
Date: 2026-12-24. Commit: fc642405e1. Batch: batch-03 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (5)
Skill result: tasks_appended (Phase 5, T014..T016)

Chain used below (every product route to a factory join):
- CLI `midigenesis factory` batch: src/cli/factory_batch_cli.cpp:590 -> `fac::runFactory`; studio Run page
  src/gui/factory_run_page.cpp:453 and Ask view src/gui/factory_ask_view.cpp:251 -> `runFactory` -> per cell
  src/ai/factory/factory_run.cpp:1309 `joinContinued` -> src/ai/factory/factory_join.cpp:501 -> final bar check :623
  `barProblem(..., &twiceAt)` :405 (equal BAR at the seam :454-461, empty kept :464, cleared by any other line :470-471)
  -> seam mark :624-632 ("; an empty BAR line (line N) was written twice at the cut and counted once").

Gate tests (tier_gate, Passed in gate 2): core.factory_run (tests/core_standalone/factory_run_check.cpp),
core.factory_seam_damage (tests/core_standalone/factory_seam_damage_check.cpp).

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | chain above; factory_join.cpp:454-464 | yes | core.factory_run (factory_run_check.cpp:1808-1823 the `twice` song cut three ways is joined; :1988-1992 held variants) (tier_gate) | Passed | held words "stands twice at the seam, after 1 bar" | core.factory_run (:1991), core.factory_seam_damage (:286-300) | - |
| FR-002 | factory_join.cpp:624-632 (note, and reason for inside_line seams) | yes | core.factory_run `marked` (:1826-1836; and no mark without an empty line :1836) | Passed | seam note "; an empty BAR line (line N) was written twice at the cut and counted once"; docs/cli/README.md:1072 | core.factory_run (substring check) | - |
| FR-003 | factory_join.cpp:456 (not empty, or not bare: held); :470-471 any other line clears `empty` | yes | core.factory_run (:1988 notes between the two, :1890 in the damage cases) | Passed | "repeats a bar or goes back" | core.factory_run | test does not check it: an overlay or setting line (SWELL, CC) under the first BAR line is not tested (T004 open) |
| FR-004 | joinContinued keeps the text, factory_join.cpp:637 `j.text = out` | yes | core.factory_run (:1822 `j.text == w.song`, :1825) | Passed | n/a | n/a | - |
| FR-005 | other bar-rule checks unchanged | yes | core.factory_run and core.factory_seam_damage (pinned table `kExpected`) | Passed | n/a | n/a | - |
| FR-006 | damage test, factory_seam_damage_check.cpp:267-312 | n/a (test requirement) | core.factory_seam_damage | Passed | n/a | n/a | the table is pinned to this rule's own counts (`kExpected`, :308); no comparison with MG-4182's counts exists (T010 open), so "no wrong count rose" is not shown |
| SC-001 | replay outside the repository | n/a | none (replay T012 open, no record) | not run | n/a | n/a | not in the gate and no replay record: w2063:001 taken with research's MIDI is not shown |
| SC-002 | replay outside the repository | n/a | none (T012 open) | not run | n/a | n/a | not in the gate and no replay record of the 87 + 2 songs |
| SC-003 | as FR-006 | n/a | core.factory_seam_damage | Passed | n/a | n/a | as FR-006: no comparison with MG-4182's table |
| SC-004 | test requirement | n/a | core.factory_run: "notes between the two" (:1988) is held only by the repeat check, so "every repeated BAR taken" fails it (by reading; the planted run T011 is open) | Passed | n/a | n/a | - |

## Gaps
1. FR-003: no test for an overlay or setting line under the first `BAR` line (the code holds it, factory_join.cpp:470-471,
   but nothing in core.factory_run checks it; T004 open). Task T014. [wrong-notes] (a taken song would lose or double the overlay).
2. FR-006: core.factory_seam_damage pins its own counts (factory_seam_damage_check.cpp:308 `kExpected`) and fails only
   rows "no damage"/"break lost" with a wrong MIDI (:302-306); the row-by-row comparison with MG-4182's table is not
   in any test or record (T010 open). Task T015. [wrong-notes]
3. SC-001: the w2063:001 replay (T012) has no record; not provable in the gate. Task T016. [wrong-notes]
4. SC-002: the replay of the 87 continued songs plus w391:001 and w740:001 has no record. Task T016. [wrong-notes]
5. SC-003: as gap 2. Task T015. [wrong-notes]
