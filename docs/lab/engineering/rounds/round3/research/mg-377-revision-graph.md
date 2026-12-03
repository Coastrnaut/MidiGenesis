# MG-377 Revision graph: research notes

Round 3 research note (one file per feature). Sources S650, S651 and S652 are registered in docs/lab/engineering/research/sources.json
and docs/lab/engineering/research/source-register.md. Each was read live on 2026-11-30 as a read-only page fetch. Claims are
paraphrased. Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S650 | Git, git-merge-base | DESCRIPTION; --is-ancestor; DISCUSSION | A merge base is a best common ancestor; several can exist after criss-cross merges and the plain command leaves the choice unspecified. | A deterministic nearest common ancestor (highest sequence) suffices for diff fixtures; a version is its own ancestor. | All best common ancestors now (deferred to MG-384/MG-385); choose by time (clock skew). | `core.workspace_revision_graph_standalone` checkNavigation |
| S651 | SQLite, Atomic Commit In SQLite | Sections 1-4, 9 | One transaction's changes appear all or nothing under stated hardware and file-system assumptions; broken locking or flushes defeat it. | Version, parents, head and event in one transaction make head updates atomic; storage refuses non-forward head moves. | Separate head write with repair on open (window with a dangling head). | checkAtomicHead; `test_workspace_versions` graphGuardAndReopen |
| S652 | Pro Git 10.2, Git Objects | Git Objects; Commit Objects; Object Storage | Objects are named by a hash of their content; commits name their parents, forming the history graph. | Immutable nodes named by the canonical envelope hash; recomputing component hashes detects silent alteration. | Mutable current score plus a change log (no content identity). | checkDamagedRecordSets (content) |

## Design summary

- Nodes are the existing MG-319 revision records; nothing is added to the schema. The graph is enumerated by walking
  parent links from every branch head on one read snapshot; the reachable count must equal the highest sequence.
- The check is pure and read-only: stable `ws.graph.*` codes with typed ids, never repair.
- "No destructive rewrite" is enforced twice: the service only appends, and both stores refuse a head move that is
  not to a descendant of the current head (and an existing identity or used sequence).

## Limitations

- The sources describe Git's text history and SQLite's rollback journal; the workspace uses WAL mode and structured
  music versions. Power-loss behaviour is not tested and not claimed.
- A future promotion that fast-forwards one branch onto another branch's versions would show up as a branch-chain
  finding (`ws.graph.orphan`/`ws.graph.fork`); that feature must extend the chain rule explicitly.
- The check is O(versions + parent links) per call; no measurement on very large histories was made.
