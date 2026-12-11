# MG-1204 test-name map

Old name keeps shard 1; the new names are `_2`, `_3`, `_4`. `SHARD=K/4` is passed to the script.

## cli.r6_studio_client_cli_parity (client_parity.cmake)

Case `i` (0-based index in the case list the script builds, same order as before) runs in shard `(i mod 4) + 1`.

| case indexes | test name |
|---|---|
| 0, 4, 8, ... | cli.r6_studio_client_cli_parity |
| 1, 5, 9, ... | cli.r6_studio_client_cli_parity_2 |
| 2, 6, 10, ... | cli.r6_studio_client_cli_parity_3 |
| 3, 7, 11, ... | cli.r6_studio_client_cli_parity_4 |

Each shard prints `shard` and `cases` (its own case count) in its summary; the four counts add up to the unsharded total.

## cli.r6_operator_authored_replay (authored_replay.cmake)

Units are numbered in run order: first the authored songs (after de-duplication, in their sorted order), then the
three hazard scripts. Unit `u` runs in shard `(u mod 4) + 1`, with the same four names as above (`_2.._4`).
Each shard prints `shard=K/4` in its summary.

An old failure reported as `cli.r6_studio_client_cli_parity` or `cli.r6_operator_authored_replay` now shows under the
shard that holds that case; find it with the rule above or the case id printed in the problem line.
