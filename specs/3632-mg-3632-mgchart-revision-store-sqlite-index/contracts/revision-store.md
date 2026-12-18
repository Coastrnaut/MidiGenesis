# Contract: the revision store and its index (MG-3632)

A library contract: mg::rev::RevisionStore (mg_core, Qt-free) and mg::ws::RevisionIndex (mg_workspace_qt). There is no
CLI or MCP command yet; one comes with the CLI and MCP parity work (F25) under its own id.

## Operations

| Operation | Effect | Refusals |
|---|---|---|
| putArtifact(bytes) | writes `artifacts/<sha256>` once; returns the digest | `revision.artifact` |
| addRevision(r) | writes mg.revision/1 once; returns it with its id | `revision.invalid`, `revision.unverifiable` |
| revision(id) | reads and re-hashes a record | `revision.missing`, `revision.digest` |
| setTrusted(title, original) | sets the trusted original once | `revision.trusted` |
| promote({title, candidate, expectedParent, holder, expectedGeneration}) | the five boundaries; returns the new pointer, or `{"already": true}` for a retry of a verified transaction | `revision.lease`, `revision.stale_generation`, `revision.stale_parent`, `revision.trusted` (no trusted original recorded), `revision.unverifiable`, `revision.lineage`, `revision.evidence_changed`, `revision.unavailable`, `revision.readback`, `revision.crash_injected` |
| rollback(title, expectedGeneration, holder) | returns the pointer to its prior revision; the prior pair is read back | `revision.lease`, `revision.stale_generation`, `revision.no_prior`, `revision.evidence_changed`, `revision.readback`, `revision.crash_injected` |
| recover(title) | replays the journal: `{"state": kept, aborted, rolled_back, revalidated_restored, unavailable or none}` | `revision.unavailable` |
| journal(title), pointer(title), trusted(title), scan() | read only | |
| recordCorrection({title, revision, verdictSha256, reason}) | appends one mg.revision.correction/1 line, or returns the held line with `already: true` | `revision.correction_invalid`, `revision.correction_unverified`, `revision.correction_held` |

Rules:
- Promotion order: receipts, journal prepared, pointer swap, read-back, journal verified (FR-9).
- Generation, not bytes, decides staleness (FR-4). Promotion and rollback need the live title lease (FR-11).
- Recovery restores the last verified pair or marks the pointer unavailable with an explicit error; never a sibling by
  time (FR-5).
- The trusted original and the installed reference are never written (FR-6, FR-7). A correction moves nothing (FR-14).
- Offline; no provider call and nothing downloaded (FR-8).

## Index

`RevisionIndex::rebuild(store, databasePath)` deletes the file and rebuilds it from verified JSON only, returning
`{verified, failures}`. `open(path)` opens it read-only. Queries `active`, `lineage`, `siblings`, `aliases` and
`failures` return sorted lists. Active queries never include a quarantined, partial or unverifiable record (FR-2).
