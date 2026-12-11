# MG-1204 OD-R8-15 audit rows

| test | change | reason | replacement |
|---|---|---|---|
| cli.r6_studio_client_cli_parity | now shard 1/4 (cases with index mod 4 = 0); RUN_SERIAL replaced by PROCESSORS 6, COST 80; own WORK and TEMP | the serial run of all 244 cases held the whole machine for several minutes per gate and hit 900 s under -j 24 load | shards 2..4 below; same case ids and assertions, summed counts equal the unsharded run (counts.md) |
| cli.studio_client_cli_parity.shard2 | new shard 2/4 (index mod 4 = 1) | split of the parity run | none (new; old cases moved here, test-name-map.md) |
| cli.studio_client_cli_parity.shard3 | new shard 3/4 (index mod 4 = 2) | split of the parity run | none (new) |
| cli.studio_client_cli_parity.shard4 | new shard 4/4 (index mod 4 = 3) | split of the parity run | none (new) |
| cli.r6_operator_authored_replay | now shard 1/4 (units with index mod 4 = 0); RUN_SERIAL replaced by PROCESSORS 6, COST 60; own WORK and TEMP | the serial replay of every song and hazard held the machine and hit 900 s under load | shards 2..4 below; same scripts, calls and hazard checks, summed counts equal the unsharded run |
| cli.operator_authored_replay.shard2 | new shard 2/4 | split of the replay run | none (new) |
| cli.operator_authored_replay.shard3 | new shard 3/4 | split of the replay run | none (new) |
| cli.operator_authored_replay.shard4 | new shard 4/4 | split of the replay run | none (new) |
| test_review_hub | RUN_SERIAL replaced by RESOURCE_LOCK qt-offscreen; fixed settle waits replaced by posted-event delivery and QTRY_COMPARE in the two restart tests | MG-1200 saw shellSectionSurvivesRestart fail under the lock: a timing race in event delivery (settings already live in the per-test temp dir), not shared state | same test functions and compared values; QTRY waits up to 5 s instead of a fixed settle |

## Generated table

tests/test-audit.tsv (MG-1163) gains the six shard rows and the changed properties of the three tests (run_serial
cleared, processors=6, resource_lock=qt-offscreen); line numbers of the other client.cmake rows moved. It was written
by `mg_repo_check test-audit --write` against this build's census, because governance.test_audit_complete fails when
the table misses a registered test. No row was edited by hand.

Shards 2..4 were first drafted as `<old name>_2.._4`; renamed on 2026-12-11 (lead) so the names and audit rows carry
no history wording; they are registered from tests/operator_shards.cmake. The runs in counts.md, planted.md and
repeat-20.md used the draft names for the same commands.
