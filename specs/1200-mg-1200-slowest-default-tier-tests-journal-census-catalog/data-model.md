# Data model: MG-1200

| Entity | Fields | Rules |
|---|---|---|
| Journal fixture output | `<build>/.../journal-reference/`: template/ (planted tree), labels.txt (one label per kill point, reference order), root.txt (reference content root), kpt005.txt (`pass` or `fail: <message>`) | written only when complete (labels and root after the reference passes); shards fail KPT-000 when a file is missing |
| Kill-point shard | name, K/N, work dir (unique per shard), points (indexes i with i mod N = K-1 of the 60) | union over K = the 60 points, each once |
| Census shard | name, song range A-B, work dir, report file | ranges 1-6, 7-12, 13-18, 19-24; seeds 20261203 + song |
| Census song template | `<work>/template-NN` | imported once; copy-equals-import check per song |
| Catalog example | number N (assigned before dispatch), folder exN or reqN, lane (0 = key ring, serial), path (direct or shell) | output printed in example order |
| Old-to-new map row | old test, old cases (points or songs), new test per case | one per old test that is split |
| OD-R8-15 audit row | test, change, reason, replacement | one per changed or added test |

States: fixture not run → shards Not Run (fail); fixture failed → shards Not Run (fail); fixture passed → shards run.
