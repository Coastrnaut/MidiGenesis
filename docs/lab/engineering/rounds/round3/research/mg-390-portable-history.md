# MG-390 Portable history: research notes

Round 3 research note (one file per feature). Source S874 is registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md; it was read live on 2026-12-01 as a read-only page fetch. MG-347/MG-353 sources cover
the consistent snapshot and the archive container. Claims are paraphrased. Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S874 | Git, git-bundle | DESCRIPTION; BUNDLE FORMAT; OBJECT PREREQUISITES; OPTIONS verify | A bundle carries the references it moves with the objects they need, and is verified complete before use. | Manifests list heads, the whole graph, names, removed sequences and every referenced object with a digest; verification recomputes and checks them. | Database file alone; a new manifest schema version. | `core.workspace_history_manifest_standalone`; `test_history_portability` |

## Design summary

- `buildHistoryManifest` (mg_core): branches by id (kind, head, fork point, archived), versions by sequence (ordered
  parents, part hashes, author), active names, removed sequences (MG-389 cleanup records), referenced objects (version
  parts plus MG-363 candidate records and patches still stored), SHA-256 digest of the canonical JSON.
- The MG-347 snapshot summary carries it as an optional `history` member, so every backup and MG-353 archive includes it;
  verification recomputes it from the copy, checks every listed object, refuses differences and compares older
  manifests without it as before.
- Transcripts stay excluded by default (MG-355); the description holds ids, hashes, person-typed names and author labels.

## Limitations

- The description grows with the number of versions (one entry each); the manifest size limit (64 MiB) is an estimate
  of roughly 50,000+ versions, not measured beyond the tested sizes.
- Archive encryption remains separate research.
