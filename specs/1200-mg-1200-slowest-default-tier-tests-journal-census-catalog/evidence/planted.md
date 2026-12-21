# MG-1200 planted failures (catalog part, T023)

| test | mutation | result |
|---|---|---|
| cli.r6_studio_catalog_sufficiency | `jobs.front().want += 1` before the catalog-order judging (the first example expects the wrong exit) | Failed: "FAIL good [info example on midigenesis_ws.exe exit 0 want 1]", "FAIL exRun > 0 && exOk == exRun", "sufficiency (2 failures)"; reverted |

Run 2026-12-11 ~18:20 EST on 13f3b8d40, Release, through the test token (gate at 7b4afbfc4 on the machine). Details in
catalog-notes.md. Census planted runs: below. Journal family (KPT/JAT): no planted run is recorded;
the family was retired by cf1b87619f before any was, and it is out of scope since the amendment of 2026-12-21.

## Census part (T018)

Temporary edit of tests/cli/studio/script/kill_census.cpp (switched by an environment variable, never committed), run with
`--songs 1-1` through the test token, Release, 2026-12-20 on 79c316dc5b. Reverted afterwards.

| mutation | result |
|---|---|
| none (same binary) | OK: atomic runs 9, integrity errors 0, lost versions 0 |
| an integrity problem added after the child run | Failed: "FAIL main-01 atomic kill after line 1: sqlite integrity" (integrity errors 10) |
| one earlier revision removed from the state read after the child run | Failed: "FAIL main-01 atomic kill after line 1: lost version rev_..." (lost versions 10) |
| the state of an atomic run set to partial | Failed: "FAIL main-01 atomic kill after line 1: partial state on main in an atomic run" |
| the copied template's content changed | Failed: "FAIL main-01 copy differs from import" |

The lost-version mutation was first NOT detected. The census asked `history()` for 10000 revisions, the service refuses more
than 1000, and the refusal was ignored, so the check compared an empty set. That was so since the census was written (MG-697),
before this feature: the "lost versions 0" in census-counts.md, before and after the split, was not evidence. Commit
506dc36046 reads within the limit and reports a refused or empty history as a problem. This makes the test prove what it
already claimed; it is the one deliberate change to what a test checks in this feature.
