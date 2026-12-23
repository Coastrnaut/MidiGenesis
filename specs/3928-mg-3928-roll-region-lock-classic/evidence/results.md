# MG-3928: test run

22 December 2026, Windows, Release. The shared build of batch Q at 8aff65a9b8. `src/pianoroll/edit.cpp` there is the one of this branch;
`tests/gui/test_roll_region_lock.cpp` differs only in how a loop variable is declared (needed for macOS), `studio_edit.cpp` also has a part of MG-4152.

124 tests ran: 123 passed, 1 failed. The failed one is `governance.r6_test_honesty`. It names four reasons in
`tests/r6/end_user_paths/honesty-reasons.json` that no test uses any more (MG-4063, MG-4064, MG-4120, MG-4160). None of them belongs to this feature.

| Test | Result | Seconds |
|---|---|---|
| `backlog.mg_3928.ac01` | passed | 0.96 |
| `backlog.mg_3928.ac02` | passed | 7.15 |
| `backlog.mg_3928.ac03_planted` | passed | 0.77 |
| `backlog.mg_3928.ac04_cli` | passed | 1.12 |
| `cli.r6_studio_edit` | passed | 3.74 |
| `governance.interface_index` | passed | 11.03 |
| `governance.interface_index_selftest` | passed | 1.21 |
| `governance.r6_test_honesty` | failed, see above | 13.39 |
| `test_region_lock_cli_golden` | passed | 2.27 |
| `test_region_lock_panel` | passed | 1.48 |
| `test_roll_region_lock` | passed | 37.74 |
| `*pianoroll*` (34 tests) | passed | |
| `*studio_edit*` (1 tests) | passed | |
| `backlog.cap_0492c.ac01_region_lock_panel_cli_golden` | passed | |
| `cli.studio.*` (29 tests) | passed | |
| `cli.studio_album_links` | passed | |
| `cli.studio_analyze_reports` | passed | |
| `cli.studio_client_archive_deep_path` | passed | |
| `cli.studio_client_cli_parity.shard2` | passed | |
| `cli.studio_client_cli_parity.shard3` | passed | |
| `cli.studio_client_cli_parity.shard4` | passed | |
| `cli.studio_critique.local_qwen` | passed | |
| `cli.studio_critique_facts` | passed | |
| `cli.studio_critique_s5a_loopback` | passed | |
| `cli.studio_critique_sources` | passed | |
| `cli.studio_export_ai_provenance` | passed | |
| `cli.studio_export_production` | passed | |
| `cli.studio_hook_recurrence` | passed | |
| `cli.studio_melody_motifs_shared` | passed | |
| `cli.studio_mgl_repair_counterexamples` | passed | |
| `cli.studio_part_context_section` | passed | |
| `cli.studio_song.best_of_n_plan` | passed | |
| `cli.studio_song_launch` | passed | |
| `cli.studio_theory_commands` | passed | |
| `cli.studio_theory_details` | passed | |
| `cli.studio_theory_key_phrase` | passed | |
| `core.region_locks` | passed | |
| `test_layered_roll*` (26 tests) | passed | |

## Planted fault

`backlog.mg_3928.ac03_planted` holds it: each edit that must be refused is made once more with the region locks taken out of the song, as if the check
did not exist. The test fails when no lock is broken then. It passed, so the check is what holds the locks.

## Log

`t3928.log` (22 Dec 23:33), copied to `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/` with a SHA256SUMS file. It names the shared build
`q-try-8aff65a9b8` and holds all 124 tests; every row of the table above was compared with it on 23 December and stands in it.
