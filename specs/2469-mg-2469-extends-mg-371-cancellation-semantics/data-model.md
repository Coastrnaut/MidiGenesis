# Data model: MG-2469

## PaletteRunRefusal (mg::shell)
- `code`: always `palette.stale_revision`
- `reason`: "the song changed since this list was built (built at <A>, now <B>); the list was refreshed, choose again"
  (`<B>` is "none" when the current revision is empty)
- Returned by `paletteRunCheck(builtAt, current)`: none when `builtAt` is empty or equal to `current`.

## LateCandidate (mg::orch)
- `task`: ws::TaskId (a task the cancel record lists as cancelled)
- `candidateRevision`: ws::RevisionId
- `candidateHash`: envelope content hash
- `createdAt`: ws::UtcTime (at or after the cancel record time)
- Order: cancel record task order, then `listCandidates` order.
- `SessionCanceller::lateCandidates(session)`: empty when no cancel record exists; read-only.
