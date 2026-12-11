# MG-1204 T010: --repeat until-fail:20 proof

Run under the first draft shard names `<old name>_2.._4`; since 2026-12-11 ~17:20 EST shards 2..4 are
`cli.studio_client_cli_parity.shardK` and `cli.operator_authored_replay.shardK` (same commands, WORK folders, cases).

Test list (12): the 8 shards, test_review_hub, test_levels, test_role_views_dock, test_ab_audition.
Command: `ctest --preset agent-ninja-release --tests-from-file <list> --repeat until-fail:20 -j 24 --timeout 1800`
through the test token, below normal.

## Attempt 1 (2026-12-11 15:24-15:35 EST, build f098fb1de) - void, machine event

The parity shards ran first and passed 52 times (shard 1: 15, shard 2: 14, shard 3: 7, shard 4: 16) with gate
G-R8-6 on the machine. At 15:30-15:32 EST the four parity shards failed together, each with "op-normalize exited
3221225794" (0xC0000142, process start failure), and every test started after that (the four replay shards and the
four Qt tests) ended with exit code 0xC0000142 before running a case. The lead traced the start failures to a session
restart on the machine at 15:30-15:32 (popups on the owner's screen); they hit every process start, not these tests.
The attempt is void and is not counted; no test was moved back to RUN_SERIAL on its account.

## Attempt 2 (2026-12-11 15:42-16:18 EST, build 4c94ee193 = branch + origin/main with a35166616) - pass

ctest: "100% tests passed out of 12", rc 0, 2146.5 s wall. No test needed a rerun; no failure, timeout or
0xC0000142 line in the log. The machine was shared with the other build slots during the run (their Release builds and
tests through the tokens); the slow tail of the parity times (max 225-313 s against a median near 50 s) shows that load.
No gate held gate.lock when the token was taken.

| test | runs passed | mean (s) | max (s) |
|---|---|---|---|
| cli.r6_studio_client_cli_parity | 20/20 | 51.1 | 250.9 |
| cli.r6_studio_client_cli_parity_2 | 20/20 | 52.8 | 312.8 |
| cli.r6_studio_client_cli_parity_3 | 20/20 | 83.1 | 307.9 |
| cli.r6_studio_client_cli_parity_4 | 20/20 | 48.5 | 225.8 |
| cli.r6_operator_authored_replay | 20/20 | 31.0 | 38.0 |
| cli.r6_operator_authored_replay_2 | 20/20 | 29.9 | 36.8 |
| cli.r6_operator_authored_replay_3 | 20/20 | 28.3 | 37.4 |
| cli.r6_operator_authored_replay_4 | 20/20 | 25.2 | 91.3 |
| test_review_hub | 20/20 | 6.3 | 7.0 |
| test_levels | 20/20 | 1.5 | 1.9 |
| test_role_views_dock | 20/20 | 1.2 | 2.0 |
| test_ab_audition | 20/20 | 0.7 | 1.1 |

Every max stays well under the unchanged timeouts (900 s for the shards, 300 s for test_review_hub). No test goes
back to RUN_SERIAL.

## Attempt 3, beside a gate (2026-12-11 16:36-17:03 EST, build 4c94ee193) - pass (T016)

The 8 shards only, same command. gate.lock was held for the whole run: the gate at 69bdf1c16 (started 15:48 EST) at
the request, and the gate at ae136d00c (started 16:44 EST) at the end. ctest: "100% tests passed out of 8", rc 0,
1588.4 s wall.

| test | runs passed | mean (s) | max (s) |
|---|---|---|---|
| cli.r6_studio_client_cli_parity | 20/20 | 16.7 | 22.1 |
| cli.r6_studio_client_cli_parity_2 | 20/20 | 17.9 | 22.7 |
| cli.r6_studio_client_cli_parity_3 | 20/20 | 63.4 | 301.4 |
| cli.r6_studio_client_cli_parity_4 | 20/20 | 15.6 | 20.5 |
| cli.r6_operator_authored_replay | 20/20 | 46.7 | 156.9 |
| cli.r6_operator_authored_replay_2 | 20/20 | 46.5 | 161.3 |
| cli.r6_operator_authored_replay_3 | 20/20 | 46.6 | 162.7 |
| cli.r6_operator_authored_replay_4 | 20/20 | 17.1 | 22.3 |
