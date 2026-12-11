# MG-1204 T002/T006: unsharded counts against the summed shard counts

Run under the first draft shard names `<old name>_2.._4`; since 2026-12-11 ~17:20 EST shards 2..4 are
`cli.studio_client_cli_parity.shardK` and `cli.operator_authored_replay.shardK` (same commands, WORK folders, cases).

Build: merged slot build (f098fb1de, Release, Ninja). Shards: the 8 tests at -j 24 through the test token, 14:12 EST,
all passed (ctest "100% tests passed out of 8", 200.8 s wall). Unsharded: both scripts by hand with `-DSHARD=1/1` and the
ctest command line and PATH of shard 1, through the test token, 14:57-15:03 EST, both rc 0. Gate G-R8-4 was running
on the machine during both.

## Parity (client_parity.cmake)

| field | shard 1 | shard 2 | shard 3 | shard 4 | sum | unsharded |
|---|---|---|---|---|---|---|
| cases | 61 | 61 | 61 | 61 | 244 | 244 |
| both_ran | 55 | 55 | 54 | 54 | 218 | 218 |
| refused_before_start | 6 | 6 | 7 | 7 | 26 | 26 |
| identical | 61 | 60 | 61 | 61 | 243 | 243 |
| product_nondeterministic | - | e057 export | - | - | e057 export | e057 export |
| problems | 0 | 0 | 0 | 0 | 0 | 0 |
| time (s) | 61.4 | 67.4 | 139.3 | 62.2 | max 139.3 | ~360 |

## Replay (authored_replay.cmake)

`songs` is the size of the de-duplicated song list each shard reads (24 in every shard); the units are split.

| field | shard 1 | shard 2 | shard 3 | shard 4 | sum | unsharded |
|---|---|---|---|---|---|---|
| scripts | 6 | 6 | 6 | 6 | 24 | 24 |
| calls_replayed | 24 | 24 | 24 | 24 | 96 | 96 |
| unrecorded | 0 | 0 | 0 | 0 | 0 | 0 |
| hazards_flagged | 1 | 1 | 1 | 0 | 3 | 3 |
| problems | 0 | 0 | 0 | 0 | 0 | 0 |
| time (s) | 74.7 | 72.3 | 70.3 | 66.0 | max 74.7 | ~120 |

Result: every summed count equals the unsharded count (FR/SC: same case ids and assertions, nothing dropped).
