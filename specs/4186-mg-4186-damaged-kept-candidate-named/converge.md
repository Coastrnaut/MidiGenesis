# Convergence: MG-4186 a damaged kept candidate is named, the others stay usable

Run 2026-12-23 on fix/studio-faults-2 (tests at 98684d316d; the extended old-stop plant of reader W is not run yet). Logs in
C:/GIT/MidiGenesis-tmp/spec6-logs/studio-faults-2/: sf2-clean.log (all passed), sf2-plant1.log (planted-4186-fetch, planted-4186-buttons-enabled),
sf2-plant2.log (planted-4186-restore), sf2-plant3.log (planted-4186-old-stop, the version that stopped only at a record that
is not JSON); each plant was reverted afterwards. Tests are backlog.mg_4186.* unless named.

| Item | Where it is met | Test | Gap |
|---|---|---|---|
| FR-001 one bad record never stops the reading | src/orchestration/candidates/candidate_flow.cpp:210 setAside, :240-255, :272-290, :324 | ac03_nothing_deleted (core damaged_candidate_check), ac01, ac04; planted-4186-fetch fails ac03, test_damaged_candidate, ac02 (sf2-plant1.log); planted-4186-restore fails ac03 (sf2-plant2.log); planted-4186-old-stop fails ac03, ac04 (sf2-plant3.log) | the tab test ac01 never failed (T014) |
| FR-002 number, id, code, words | src/orchestration/candidates/candidate_flow.cpp:210-220 (codes: store code, candidate.record, candidate.altered, restore code) | ac03 (fetchAndRestore names 1, 3 and 4 by number and code), ac04 | none |
| FR-003 readable ones usable exactly as before | reading only; apply, undo and approval code unchanged | ac02_damaged_not_applied (candidate 3 applies), test_candidate_flow_gui | none; the ledger's "listened to, compared" is a wording note (T017) |
| FR-004 reading writes nothing | the reading calls no store write | ac03 (event ids equal, damaged_candidate_check.cpp:109, :191) | none |
| FR-005 a damaged one cannot be applied or discarded | not in the usable list (candidate.unknown); src/gui/candidate_flow_panel.cpp:149 buttons off | ac02; planted-4186-buttons-enabled fails ac02 (sf2-plant1.log) | none |
| FR-006 tab rows after the readable ones, status count | candidate_flow_panel.cpp:110-126, :117 kDamagedRole | ac01_tab_names_damaged | none |
| FR-007 `candidates DIR [--branch B] [--json]`, read-only | src/cli_ws/ws_cli.cpp:404-452 cmdCandidates | ac04_command_line_names_damaged (namesDamaged, noDamage, branchScoped) | none |
| FR-008 a store that cannot be read still fails | reload returns store-wide failures | ac03 (damaged_candidate_check.cpp:195), ac04 (storeUnreadable) | none |
| FR-009 no record bytes in the words | fixed words only in setAside | ac03, ac04 (the words compared) | none |
| US1/AC1 tab lists 1 and 3, names 2 | as FR-006 | ac01 | no planted fault has failed it yet (T014) |
| US1/AC2 candidate 3 applies | as FR-003 | ac02 | none |
| US1/AC3 damaged row: buttons off, status names it | as FR-005 | ac02; planted-4186-buttons-enabled (sf2-plant1.log) | none |
| US1/AC4 nothing deleted | as FR-004 | ac03 | none |
| US2/AC1 text output | as FR-007 | ac04; planted-4186-old-stop fails it (sf2-plant3.log) | none |
| US2/AC2 JSON | as FR-007 | ac04 | none |
| US2/AC3 no damage: empty array | as FR-007 | ac04 (noDamage) | none |
| SC-001 2 of 2 listed and usable |  | ac01, ac02, ac04 (sf2-clean.log) | none |
| SC-002 1 of 1 named in both places |  | ac01, ac04 | none |
| SC-003 0 records or events changed |  | ac03 | none |
| SC-004 0 damaged ones applied or discarded |  | ac02, ac03 | none |
| SC-005 each scenario fails with its fault planted |  | ac02, ac03, ac04 by planted runs (sf2-plant1..3.log) | ac01 not yet (T014); quickstart.md:11 still names define switches (T016) |
| Edge: all damaged, discarded damaged, damaged copy of a readable id |  | ac03 (damaged_candidate_check.cpp:94, :123, :131) | none |
| Edge: child of a damaged parent |  | ac03 (fetchAndRestore) | none |
| Edge: the store fails as a whole | as FR-008 | ac03, ac04 | none |
| Edge: old mg.candidate/1 records | reading of version 1 unchanged | test_candidate_flow_gui, core.candidate_flow (unchanged) | none |

Open: T014 (the extended old-stop plant, which also stops at valid JSON that is no candidate, run once so ac01 can
fail), T016 (quickstart names the patch files), T017 (the lead's wording note). Not met until those are done.
