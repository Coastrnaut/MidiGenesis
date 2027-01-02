# Contract: newer notes in a merge (MG-4929)

- Report of a merge, preview and applied: `newer_notes` {since_version, since_revision, parts} and `changed_since_draft` with "This merge takes
  out newer notes of the song: Lead, bars 3-4 (2 notes). What it brings has none of the changes made to the song's notes since version 1."
  Both are missing when nothing goes. `midigenesis_ws merge` prints the sentence.
- Merge window: the sentence is under the conflicts after Prepare, follows the answers, and is added to "Merged into main."
- `chartproj::importChart(..., baseToken)`: with a version, `ws.service.stale` when the branch is at another one; without, as before.
- `studio run --atomic`: `ws.service.stale` as before, now for every change up to the store.
