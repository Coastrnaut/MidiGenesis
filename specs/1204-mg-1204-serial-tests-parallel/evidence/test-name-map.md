# MG-1204 test-name map

Old name keeps shard 1; shards 2..4 are `cli.studio_client_cli_parity.shardK` and `cli.operator_authored_replay.shardK`
(registered from tests/operator_shards.cmake). The evidence runs before 2026-12-11 17:20 EST used the first draft names
`<old name>_2.._4` for the same commands, WORK folders and cases. `SHARD=K/4` is passed to the script.

## cli.r6_studio_client_cli_parity (client_parity.cmake)

Case `i` (0-based index in the case list the script builds, same order as before) runs in shard `(i mod 4) + 1`.

| case indexes | test name |
|---|---|
| 0, 4, 8, ... | cli.r6_studio_client_cli_parity |
| 1, 5, 9, ... | cli.studio_client_cli_parity.shard2 |
| 2, 6, 10, ... | cli.studio_client_cli_parity.shard3 |
| 3, 7, 11, ... | cli.studio_client_cli_parity.shard4 |

Each shard prints `shard` and `cases` (its own case count) in its summary; the four counts add up to the unsharded total.

## cli.r6_operator_authored_replay (authored_replay.cmake)

Units are numbered in run order: first the authored songs (after de-duplication, in their sorted order), then the
three hazard scripts. Unit `u` runs in shard `(u mod 4) + 1`, named cli.r6_operator_authored_replay
(shard 1) and cli.operator_authored_replay.shard2..4.
Each shard prints `shard=K/4` in its summary.

An old failure reported as `cli.r6_studio_client_cli_parity` or `cli.r6_operator_authored_replay` now shows under the
shard that holds that case; find it with the rule above or the case id printed in the problem line.
