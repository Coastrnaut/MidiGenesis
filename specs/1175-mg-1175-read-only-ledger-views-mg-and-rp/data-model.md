# Data model: Read-only ledger views (MG and RP)

## Ledger view
- kind (`MG` or `RP`), path, read commit, last-change commit, digest before, digest after, freshness (`current`,
  `stale`, `unavailable`), reason (for unavailable), items.
- Rule: digest before equals digest after; otherwise the build fails.

## View item
- id, name, state (copied as-is; unknown words shown with a notice).

## Snapshot (`manual/ledgers/snapshots/<kind>-<commit>.json`)
- kind, commit (in the file name), content (the ledger file at that commit).

## Coverage verdict
- requirement id, verdict (`covered`, `stale`, `unverified`, `missing`), the links used.

## View finding
- source (record or ledger), kind (`unknown-ledger-item`, `unavailable`, `digest-changed`), plain message.
- An unknown state word is a notice on the view, not a finding, and does not change the exit code.
