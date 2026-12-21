# MG-1200 kill census: counts before (one test, songs 1-24) and after (4 shards)

before (cli.r6_studio_script_kill_census, earlier slot-3 run): atomic runs 216 (none 215, every 1), killed at line boundaries 120, killed in the commit 48, planted failures 48, reruns 167 (identical 167), per-line runs 24 (partial 24), integrity errors 0, lost versions 0

cli.r6_studio_script_kill_census: atomic runs 54 (none 53, every 1), killed at line boundaries 30, killed in the commit 12, planted failures 12, reruns 41 (identical 41), per-line runs 6 (partial 6), integrity errors 0, lost versions 0
cli.r6_studio_script_kill_census_2: atomic runs 54 (none 54, every 0), killed at line boundaries 30, killed in the commit 12, planted failures 12, reruns 42 (identical 42), per-line runs 6 (partial 6), integrity errors 0, lost versions 0
cli.r6_studio_script_kill_census_3: atomic runs 54 (none 54, every 0), killed at line boundaries 30, killed in the commit 12, planted failures 12, reruns 42 (identical 42), per-line runs 6 (partial 6), integrity errors 0, lost versions 0
cli.r6_studio_script_kill_census_4: atomic runs 54 (none 54, every 0), killed at line boundaries 30, killed in the commit 12, planted failures 12, reruns 42 (identical 42), per-line runs 6 (partial 6), integrity errors 0, lost versions 0

sum after: atomic runs 216 (none 215, every 1), line 120, commit 48, planted 48, reruns 167 (identical 167), per-line 24 (partial 24), integrity 0, lost 0 = before. Each shard passes its own sensitivity check (partial 6).
times (slot-3, -j 8 beside the other 5 tests of the run): 102.1, 99.9, 95.3, 93.2 s; before 316.8 s (slot) / 240.6 s (gate).

Rerun with the repaired lost-version check (506dc36046), 2026-12-20: all four shards pass with the same counts as above,
lost versions 0 now compared against a non-empty revision set for all 24 songs.
