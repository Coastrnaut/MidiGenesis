# MG-322 Workspace service API: research notes

Round 3 research note (one file per feature). New source S473 is registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md; it was read live on 2026-11-30 as a read-only page fetch. Earlier sources S366, S367,
S373 and S376 (ADR R3-0001) also apply. Claims are paraphrased. Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S473 | SQLite, Isolation In SQLite | "Isolation Between Database Connections", "Isolation And Concurrency" | One writer at a time. In WAL mode a read transaction sees a fixed snapshot from its start. A stale reader that tries to write fails, and BEGIN IMMEDIATE avoids that by taking the write lock first. | The storage port offers a consistent read snapshot and one write transaction. The service re-reads the branch head inside that write transaction, so the stale check and the write cannot race. | Check the token before opening the write transaction (rejected: check-then-act race). | `core.workspace_service_standalone`: 8 threads commit against one base, exactly 1 wins and 7 are refused as stale. |
| S376 | SQLite, BEGIN TRANSACTION (registered for MG-317) | "DEFERRED, IMMEDIATE and EXCLUSIVE transactions" | BEGIN IMMEDIATE takes the write lock up front. | Every service mutation is one write transaction. | Deferred transactions (rejected: they can fail with busy partway through). | The same test, plus the rollback test (a failed commit leaves nothing visible). |
| S367, S373 | RFC 9562 section 8, Git hash transition (registered for MG-318/MG-321) | Security considerations | Identifiers and hashes name things. They do not authorize anything. | The caller (person, agent, system) is bound by the host, never read from the command payload. Agents cannot change main, change locks or approve. | Trust an "actor" field in the request (rejected: an MCP client could claim to be the person). | Command-contract test: an MCP request that claims `"caller":"user"` is still refused. |

Limitations: these are living documents. The in-memory reference store only proves the contract. Durability
evidence belongs to MG-323. Nothing here was measured on real hardware.
