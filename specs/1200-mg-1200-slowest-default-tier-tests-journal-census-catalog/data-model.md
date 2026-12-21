# Data model: MG-1200

> Scope amendment 2026-12-21 (spec.md, lead decision): the journal family is out of scope, retired by cf1b87619f. Everything
> here about governance.r6_journal_*, KPT-* and JAT-* is the record of the design built in 43c1f1a30f, not a requirement.

| Entity | Fields | Rules |
|---|---|---|
| Journal fixture output | `<build>/.../journal-reference/`: template/ (planted tree), labels.txt (one label per kill point, reference order), root.txt (reference content root), kpt005.txt (`pass` or `fail: <message>`) | written only when complete (labels and root after the reference passes); shards fail KPT-000 when a file is missing |
| Kill-point shard | name, K/N, work dir (unique per shard), points (N = 4: i mod 4 = K-1; N = 8: K = 3 holds i mod 4 = 2, the other 45 dealt round-robin to K = 1, 2, 4..8) | union over K = the 60 points, each once; only `_3` serial |
| Template copy proof | freeze manifest hash, `git rev-parse HEAD` of template and copy; modification times kept | equal, else KPT-000 / JAT-000 |
| Census shard | name, song range A-B, work dir, report file | ranges 1-6, 7-12, 13-18, 19-24; seeds 20261203 + song |
| Census song template | `<work>/template-NN` | imported once; copy-equals-import check per song |
| Catalog example | number N (assigned before dispatch), folder exN or reqN, lane (0 = key ring, serial), path (direct or shell) | output printed in example order |
| Old-to-new map row | old test, old cases (points or songs), new test per case | one per old test that is split |
| OD-R8-15 audit row | test, change, reason, replacement | one per changed or added test |

States: fixture not run → shards Not Run (fail); fixture failed → shards Not Run (fail); fixture passed → shards run.
