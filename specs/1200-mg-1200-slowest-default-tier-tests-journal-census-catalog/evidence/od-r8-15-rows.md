# MG-1200 OD-R8-15 audit rows

| test | change | reason | replacement |
|---|---|---|---|
| governance.r6_journal_reference | new setup test (FIXTURES_SETUP r6_journal_reference) | the planting, reference run and KPT-005 repeated in every kill-point shard and in governance.r6_journal_atomic | one planting, one reference run on a proven copy, KPT-005 once (fails itself) |
| governance.r6_journal_kill_points | `--shard 1/8 --fixture`; 7 of the 60 points (map) | longest default-tier test (334 s at the gate) | shards _2.._8 take the rest (evidence/test-name-map.md) |
| governance.r6_journal_kill_points_2 | `--shard 2/8 --fixture`; 7 points | as above | as above |
| governance.r6_journal_kill_points_3 | `--shard 3/8 --fixture`; exactly old shard 3/4's 15 points; RUN_SERIAL kept (MG-1197 reason) | timing-sensitive kill points stay in the one serial shard | none (same points) |
| governance.r6_journal_kill_points_4 | `--shard 4/8 --fixture`; 7 points | as above | as above |
| governance.r6_journal_kill_points_5 .. _8 | new shards, 6 points each, parallel | the 45 non-serial points spread over 7 parallel shards | from old shards 1, 2 and 4 (map) |
| governance.r6_journal_atomic | `--fixture`: adopts a copy of the template, reads labels and reference root | its own planting and reference run (about 90 s) | governance.r6_journal_reference; JAT ids unchanged |
| core.platform_run_command_threads | new test | FR-017: runCommand no longer changes process-wide state, so several threads may call it | none (new) |
| cli.r6_studio_script_kill_census (_2, _3, _4 new) | 4 shards of 6 songs; one import per song into template-NN, copy per case, first copy checked against a fresh import | 240-317 s, one import per case (264 imports) | summed counts equal the old run's (evidence/census-counts.md) |
| cli.r6_studio_catalog_sufficiency | examples, invalid inputs and ablations planned in catalog order, run on 4 workers (keys examples on worker 0 in order), one `{project}` template copied per example, quotable examples started through runCommand | 282 s at -j 1, one of the slowest default-tier tests | same checks judged in catalog order; counts unchanged (catalog-notes.md); planted failure still fails (planted.md) |
