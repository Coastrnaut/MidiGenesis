# MG-1200 old-to-new map: governance.r6_journal_kill_points family

Kill points are the 60 entries of the seeded list (list index 0..59: the forced first point of each kind, then
the draws of seeds 1..56). Old layout `--shard K/4`: index i ran in shard (i mod 4) + 1. New layout `--shard K/8`
(journal_kill_points.cpp, inShard): K = 3 runs exactly the old shard 3 indexes (i mod 4 = 2, the serial,
timing-sensitive shard); the other 45 indexes are dealt in list order, round robin, to K = 1, 2, 4, 5, 6, 7, 8.
`mg_core_tests r6_journal_kill_points --shard K/8 --list-points` prints each shard's indexes (checked against this
table in evidence/repeat-20.md). KPT-005 moved from every shard to governance.r6_journal_reference (once).

| index | old test (K/4) | new test (K/8) |
|---|---|---|
| 0 | governance.r6_journal_kill_points | governance.r6_journal_kill_points |
| 1 | governance.r6_journal_kill_points_2 | governance.r6_journal_kill_points_2 |
| 2 | governance.r6_journal_kill_points_3 | governance.r6_journal_kill_points_3 |
| 3 | governance.r6_journal_kill_points_4 | governance.r6_journal_kill_points_4 |
| 4 | governance.r6_journal_kill_points | governance.r6_journal_kill_points_5 |
| 5 | governance.r6_journal_kill_points_2 | governance.r6_journal_kill_points_6 |
| 6 | governance.r6_journal_kill_points_3 | governance.r6_journal_kill_points_3 |
| 7 | governance.r6_journal_kill_points_4 | governance.r6_journal_kill_points_7 |
| 8 | governance.r6_journal_kill_points | governance.r6_journal_kill_points_8 |
| 9 | governance.r6_journal_kill_points_2 | governance.r6_journal_kill_points |
| 10 | governance.r6_journal_kill_points_3 | governance.r6_journal_kill_points_3 |
| 11 | governance.r6_journal_kill_points_4 | governance.r6_journal_kill_points_2 |
| 12 | governance.r6_journal_kill_points | governance.r6_journal_kill_points_4 |
| 13 | governance.r6_journal_kill_points_2 | governance.r6_journal_kill_points_5 |
| 14 | governance.r6_journal_kill_points_3 | governance.r6_journal_kill_points_3 |
| 15 | governance.r6_journal_kill_points_4 | governance.r6_journal_kill_points_6 |
| 16 | governance.r6_journal_kill_points | governance.r6_journal_kill_points_7 |
| 17 | governance.r6_journal_kill_points_2 | governance.r6_journal_kill_points_8 |
| 18 | governance.r6_journal_kill_points_3 | governance.r6_journal_kill_points_3 |
| 19 | governance.r6_journal_kill_points_4 | governance.r6_journal_kill_points |
| 20 | governance.r6_journal_kill_points | governance.r6_journal_kill_points_2 |
| 21 | governance.r6_journal_kill_points_2 | governance.r6_journal_kill_points_4 |
| 22 | governance.r6_journal_kill_points_3 | governance.r6_journal_kill_points_3 |
| 23 | governance.r6_journal_kill_points_4 | governance.r6_journal_kill_points_5 |
| 24 | governance.r6_journal_kill_points | governance.r6_journal_kill_points_6 |
| 25 | governance.r6_journal_kill_points_2 | governance.r6_journal_kill_points_7 |
| 26 | governance.r6_journal_kill_points_3 | governance.r6_journal_kill_points_3 |
| 27 | governance.r6_journal_kill_points_4 | governance.r6_journal_kill_points_8 |
| 28 | governance.r6_journal_kill_points | governance.r6_journal_kill_points |
| 29 | governance.r6_journal_kill_points_2 | governance.r6_journal_kill_points_2 |
| 30 | governance.r6_journal_kill_points_3 | governance.r6_journal_kill_points_3 |
| 31 | governance.r6_journal_kill_points_4 | governance.r6_journal_kill_points_4 |
| 32 | governance.r6_journal_kill_points | governance.r6_journal_kill_points_5 |
| 33 | governance.r6_journal_kill_points_2 | governance.r6_journal_kill_points_6 |
| 34 | governance.r6_journal_kill_points_3 | governance.r6_journal_kill_points_3 |
| 35 | governance.r6_journal_kill_points_4 | governance.r6_journal_kill_points_7 |
| 36 | governance.r6_journal_kill_points | governance.r6_journal_kill_points_8 |
| 37 | governance.r6_journal_kill_points_2 | governance.r6_journal_kill_points |
| 38 | governance.r6_journal_kill_points_3 | governance.r6_journal_kill_points_3 |
| 39 | governance.r6_journal_kill_points_4 | governance.r6_journal_kill_points_2 |
| 40 | governance.r6_journal_kill_points | governance.r6_journal_kill_points_4 |
| 41 | governance.r6_journal_kill_points_2 | governance.r6_journal_kill_points_5 |
| 42 | governance.r6_journal_kill_points_3 | governance.r6_journal_kill_points_3 |
| 43 | governance.r6_journal_kill_points_4 | governance.r6_journal_kill_points_6 |
| 44 | governance.r6_journal_kill_points | governance.r6_journal_kill_points_7 |
| 45 | governance.r6_journal_kill_points_2 | governance.r6_journal_kill_points_8 |
| 46 | governance.r6_journal_kill_points_3 | governance.r6_journal_kill_points_3 |
| 47 | governance.r6_journal_kill_points_4 | governance.r6_journal_kill_points |
| 48 | governance.r6_journal_kill_points | governance.r6_journal_kill_points_2 |
| 49 | governance.r6_journal_kill_points_2 | governance.r6_journal_kill_points_4 |
| 50 | governance.r6_journal_kill_points_3 | governance.r6_journal_kill_points_3 |
| 51 | governance.r6_journal_kill_points_4 | governance.r6_journal_kill_points_5 |
| 52 | governance.r6_journal_kill_points | governance.r6_journal_kill_points_6 |
| 53 | governance.r6_journal_kill_points_2 | governance.r6_journal_kill_points_7 |
| 54 | governance.r6_journal_kill_points_3 | governance.r6_journal_kill_points_3 |
| 55 | governance.r6_journal_kill_points_4 | governance.r6_journal_kill_points_8 |
| 56 | governance.r6_journal_kill_points | governance.r6_journal_kill_points |
| 57 | governance.r6_journal_kill_points_2 | governance.r6_journal_kill_points_2 |
| 58 | governance.r6_journal_kill_points_3 | governance.r6_journal_kill_points_3 |
| 59 | governance.r6_journal_kill_points_4 | governance.r6_journal_kill_points_4 |

| new test | indexes | count |
|---|---|---|
| governance.r6_journal_kill_points | 0 9 19 28 37 47 56 | 7 |
| governance.r6_journal_kill_points_2 | 1 11 20 29 39 48 57 | 7 |
| governance.r6_journal_kill_points_3 | 2 6 10 14 18 22 26 30 34 38 42 46 50 54 58 | 15 |
| governance.r6_journal_kill_points_4 | 3 12 21 31 40 49 59 | 7 |
| governance.r6_journal_kill_points_5 | 4 13 23 32 41 51 | 6 |
| governance.r6_journal_kill_points_6 | 5 15 24 33 43 52 | 6 |
| governance.r6_journal_kill_points_7 | 7 16 25 35 44 53 | 6 |
| governance.r6_journal_kill_points_8 | 8 17 27 36 45 55 | 6 |

Union: 60 of 60 indexes, each exactly once. Unchanged names: governance.r6_journal_kill_points, _2, _3, _4;
new names: _5, _6, _7, _8 and the fixture governance.r6_journal_reference. governance.r6_journal_atomic keeps its
name and JAT-001..010 and reads the fixture.

## cli.r6_studio_script_kill_census family (MG-1200 US2)

| songs | old test | new test |
|---|---|---|
| main-01..06 | cli.r6_studio_script_kill_census | cli.r6_studio_script_kill_census (`--songs 1-6`) |
| main-07..12 | cli.r6_studio_script_kill_census | cli.r6_studio_script_kill_census_2 (`--songs 7-12`) |
| main-13..18 | cli.r6_studio_script_kill_census | cli.r6_studio_script_kill_census_3 (`--songs 13-18`) |
| main-19..24 | cli.r6_studio_script_kill_census | cli.r6_studio_script_kill_census_4 (`--songs 19-24`) |
