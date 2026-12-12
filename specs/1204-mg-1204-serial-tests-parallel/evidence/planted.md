# MG-1204 T007: planted failure in each shard

Run under the first draft shard names `<old name>_2.._4`; since 2026-12-11 ~17:20 EST shards 2..4 are
`cli.studio_client_cli_parity.shardK` and `cli.operator_authored_replay.shardK` (same commands, WORK folders, cases).

Plant (temporary, reverted with `git checkout` of the two scripts; no rebuild needed, both are CMake scripts):
a `problem()` call for the first case of each shard in client_parity.cmake and for the first unit of each shard in
authored_replay.cmake. Run 2026-12-11 ~14:15 EST on the merged build (f098fb1de), the 8 shards at -j 24 through the
test token, with gate G-R8-4 running on the machine.

| test | result | planted line seen |
|---|---|---|
| cli.r6_studio_client_cli_parity | Failed | shard 1/4 at e000 |
| cli.r6_studio_client_cli_parity_2 | Failed | shard 2/4 at e001 |
| cli.r6_studio_client_cli_parity_3 | Failed | shard 3/4 at e002 |
| cli.r6_studio_client_cli_parity_4 | Failed | shard 4/4 at e003 |
| cli.r6_operator_authored_replay | Failed | shard 1/4 at unit 0 |
| cli.r6_operator_authored_replay_2 | Failed | shard 2/4 at unit 1 |
| cli.r6_operator_authored_replay_3 | Failed | shard 3/4 at unit 2 |
| cli.r6_operator_authored_replay_4 | Failed | shard 4/4 at unit 3 |

ctest: "0% tests passed, 8 tests failed out of 8" (rc 8). After the revert the same 8 shards passed (counts.md).
