# Data model: MG-3632

Source: include/midigenesis/workspace/revision_store.h. Files sit under the store root.

## Artifact (`artifacts/<sha256>`)

The raw bytes of a source chart or a credited MIDI. The name is the SHA-256 of the bytes.

## Revision (`revisions/<id>.json`, mg.revision/1, written once)

| Field | Meaning |
|---|---|
| id | SHA-256 of the record without its id (from the file name) |
| title | three-digit catalogue id |
| kind | original, step, final, sibling |
| parent | parent revision id; empty for an original |
| pair | {source, midi} SHA-256 digests; both artifacts must exist for a verified revision |
| receipts | receipt digests that justify the revision |
| alias | optional display alias, never identity |
| status | verified, partial, quarantined, unverifiable |
| failure | the reason for a status other than verified |

A verified revision that is not an original needs an existing verified parent (`revision.unverifiable` otherwise).

## Trusted original (`trusted/<title>.json`)

The trusted original O for the title, set once from an original revision. Never moved by this store.

## Pointer (`pointers/<title>.json`)

title, revision, pair, generation, prior (the previous revision), txn (the transaction id), verified, available and
error. Replaced atomically (write a new file, then rename).

A transaction is identified by title, expected parent, candidate and expected generation (FR-10).

## Journal (`journal/<title>.jsonl`, append-only)

One line per step of a selection or recovery. States: prepared, switched, verified, aborted, rolled_back, unavailable.
Each line names the prior and proposed revisions and the generation.

## Lease (`leases/<title>.json`)

The MG-3629 title lease: holder, generation, renewed, released. Promotion and rollback need the live holder.

## Correction (`corrections/<title>.jsonl`, mg.revision.correction/1, amendment 001)

title, revision, verdict SHA-256 (64 lowercase hex) and reason. At most one per title; never rewritten.

## Index (Qt layer, a disposable SQLite file)

- Verified revisions, queried by `active(title)`, `lineage(revision)`, `siblings(revision)` and `aliases(title)`.
- A failure table of `{id, reason}` for unreadable, digest-mismatched, artifact-missing and non-verified records.
- Rebuilt from the JSON store alone; counts of verified records and failures are returned by the rebuild.
