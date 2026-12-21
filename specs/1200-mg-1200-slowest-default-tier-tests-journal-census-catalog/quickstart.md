# Quickstart: verify MG-1200

> Scope amendment 2026-12-21 (spec.md, lead decision): the journal family is out of scope, retired by cf1b87619f. Everything
> here about governance.r6_journal_*, KPT-* and JAT-* is the record of the design built in 43c1f1a30f, not a requirement.

From the slot root, after configure and a Release build (build token; tests through the test pool, at most 4 helper
processes per script):

1. Before any change: `ctest --show-only=json-v1 > listing-before.txt`; save the current outputs of the six tests
   (points per shard, census counts, catalog counts).
2. Journal: `ctest -R "governance\.r6_journal_kill_points_5$"` alone → the fixture runs first (pulled in), then the shard.
3. Plant a reference failure and, separately, a KPT-005 mismatch (mutations) → the fixture fails, every dependent
   "Not Run", ctest exit non-zero.
4. `ctest -R "governance\.r6_journal_(reference|kill_points|atomic)" --repeat until-fail:20 -j 24` while a slot build
   runs → 20/20; else switch to 4 shards and repeat. Log to evidence/repeat-20.md.
5. Union of the shards' point lists = the old 60 points (from `--list-points`), `_3`'s list = old shard 3's 15 points,
   map in evidence/test-name-map.md; only `_3` is RUN_SERIAL in the listing.
5a. Each shard's log shows the copy proof (manifest hash and HEAD equal); a planted HEAD change in a copy fails KPT-000.
5b. `ctest -R core.platform_run_command_threads --repeat until-fail:20` passes.
6. Census: 4 shards pass; summed counts equal the old counts from step 1.
7. Catalog: passes; counts and EXPECT lines equal step 1; `shell examples` list recorded.
8. Planted mutation per assertion family (spec User Story 4) → each fails with its id; evidence/planted.md.
9. `ctest -R "^(governance|docs)\.|^build\.tier" -j 8` → pass; listing-after differs only by the added names.
10. After two gates: per-test times from the manifests into evidence/timing.md.
