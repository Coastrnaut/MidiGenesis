# MG-1204 T010: --repeat until-fail:20 proof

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

## Attempt 2

(pending: rerun on the merged build after origin/main a35166616)
