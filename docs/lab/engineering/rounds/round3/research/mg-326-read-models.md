# MG-326 Read models: research notes

Round 3 research note (one file per feature). Sources S473 and S477 are registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md. Both were read live on 2026-11-30 as read-only page fetches. Claims are paraphrased.
Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S477 | cppreference, std::atomic<std::shared_ptr> | Description; load/store; Notes | Concurrent non-const access to one shared_ptr object is a data race unless it is synchronized. Separate shared_ptr copies of one object may be used concurrently. | Each published model is an immutable `shared_ptr<const ReadModel>`. The publisher swaps its pointer under a short mutex. Readers keep their own copy, so a model they hold stays alive and unchanged after later commits. | `std::atomic<std::shared_ptr>` per branch (rejected: the publisher also guards a map and subscribers, and MSVC's implementation is not lock-free). Mutable model plus change events (rejected: torn reads). | `core.workspace_read_model_standalone` checkImmutabilityAndStaleRender (byte-identical held model). checkConcurrentLoadAndPublish (4 readers, 60 publications, every load verifies). |
| S473 | SQLite, Isolation In SQLite | "Isolation And Concurrency" | A read transaction sees one fixed snapshot. | Models are built from a verified snapshot taken on the writer thread after the commit succeeded. The revision token (sequence plus content hash) tags exactly that version. A render ticket compares tokens, so even an equal-content restore makes older renders stale. | Build from uncommitted staging data (rejected: could show work that was never saved). | checkWriterQueuePublishesAfterCommit; `test_workspace_writer` readModelsPublishedAfterCommitOnSqlite |

Observed on this host (2026-11-30, test output): 3528 concurrent model loads during 60 publications, with 0 torn or
unverifiable models. This is a count from one run, not a performance claim.
