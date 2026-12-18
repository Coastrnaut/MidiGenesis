# Research: MG-3632 MGChart revision store, recovery and SQLite index (F23)

Backfilled on 2026-12-18 under the 12-17 rule that every feature needs its spec files. It records the decisions carried
by the built code on origin/proto/1217 (08098016e): include/midigenesis/workspace/revision_store.h,
src/workspace/revision_store.cpp (mg_core, Qt-free) and include/midigenesis/workspace_qt/revision_index.h with its source
in src/workspace_qt (Qt Core and Qt Sql). No requirement or number changes.

## R1. Immutable JSON is the authority; content-addressed artifacts

- **Decision**: source and MIDI bytes are stored once as `artifacts/<sha256>`. A revision (mg.revision/1) is written
  once to `revisions/<id>.json`, where the id is the SHA-256 of the record without its id.
- **Rationale**: FR-1. A record that cannot change can be checked again at any time; a reader detects a damaged file by
  its digest (`revision.digest`).
- **Alternatives considered**: keep the queue_store.py layout (one mutable JSON per title). Rejected: it could not tell
  a stale writer from a retry, and it held no lineage.

## R2. One private pointer per title, with a generation

- **Decision**: `pointers/<title>.json` holds revision, pair, generation, prior, transaction id and verified flag. Each
  change writes a new file and renames it over the old one. A stale writer is detected by generation, not by bytes.
- **Rationale**: FR-3, FR-4 and scenario 3. After a rollback the pointer can return to the same bytes, so a byte check
  would accept a stale promotion; a generation check refuses it.

## R3. Five durable boundaries and a journal

- **Decision**: a promotion goes through receipts (re-verified), journal `prepared`, pointer swap, read-back and journal
  `verified`. `journal/<title>.jsonl` is append-only, with the states prepared, switched, verified, aborted,
  rolled_back and unavailable. `StoreOptions::crashAt` stops at any boundary for the drills (`revision.crash_injected`).
- **Rationale**: FR-9 lists the recovery at each boundary. A journal entry written before the swap lets recovery decide
  without guessing.

## R4. Recovery never picks by time

- **Decision**: `recover(title)` replays the journal. Before the swap the intent is aborted. A swapped but unverified
  pointer goes back to the prior pair under a new generation. A verified commit is kept when its pair is still on disk
  and verifies, else the prior pair is restored. When nothing verifies, the pointer is marked unavailable with an
  explicit error. With no prior private pointer, recovery falls back to the trusted original (FR-10).
- **Rationale**: FR-5, SC-1. Picking the newest sibling by timestamp was the failure the owner named.

## R5. The title lease is shared with the experiment controller

- **Decision**: promotion and rollback check the MG-3629 lease in `leases/<title>.json` (`revision.lease`).
- **Rationale**: FR-11. One writer per title across workspaces; the controller and the store use one lease.

## R6. The index is derived, in the Qt layer, in its own database file

- **Decision**: `mg::ws::RevisionIndex::rebuild` deletes the index file, scans the store and inserts verified revisions
  only. Quarantined, partial and unverifiable records go to a failure table with their reasons. Queries: active,
  lineage, siblings, aliases, failures. The index never decides a selection.
- **Rationale**: FR-1, FR-2, FR-8. The MG-323 adapter's workspace schema has no revision tables. A derived index needs
  no migration, so it uses the same Qt Sql library and bundled SQLite with its own disposable file (divergence note in
  spec.md and the header).

## R7. The trusted original stays put

- **Decision**: `trusted/<title>.json` is set once from an original revision and is never moved by promotion, rollback,
  recovery or a correction. The store root is set by the caller that builds the store; no command takes a client path
  to choose it (there is no CLI yet, see the tasks.md note on F25).
- **Rationale**: FR-6, FR-7, SC-4, SC-5. The private step never advances the trusted pointer or the 9A allowance, which
  stays in MG-3609 title memory.

## R8. Corrections are a separate append-only log (amendment 001)

- **Decision**: `corrections/<title>.jsonl` holds mg.revision.correction/1 lines, at most one per title, and is written
  without a lease. It never touches the pointer, the trusted original or the journal.
- **Rationale**: MG-3628 FR-4 counts at most one id per title, and a restored historical result must not rewrite
  history.

## Dependencies and placement

- The core code lives in src/workspace and include/midigenesis/workspace, which are part of mg_core and link no Qt.
  T001 says "src/core"; the store sits beside the MG-3629 controller in the same Qt-free library, as plan.md says.
- MG-3629: the title lease and the digest pair type. MG-3609: title memory, which holds the 9A allowance.
- MG-3628 FR-4: one correction per title (amendment 001). MG-3631 (replay cache) is named as a dependency in spec.md;
  the store does not call it.
- F25 (CLI and MCP parity): the commands that will expose the store. Until then it is a library.

