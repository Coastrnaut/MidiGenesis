# Research: MG-1309

## R1 Where the shared rule lives (2026-12-31)
- Decision: `mg::locationRisk` (core/song_location.h), built by MG-1315 and used by the quick start and the studio's notice.
- Rationale: one list; the record and the notice can't disagree. The 2026-12-22 plan put its own rule into durability.h; that is dropped.

## R2 Which path (2026-12-31)
- Decision: the full path of the database file. The store may be given a relative path (command line from inside the folder).

## R3 Warning order and the record
- Decision: `network_location` first, then `sync_folder`. Both are added before the read-only return. The payload keeps
  its keys; only the array gains an entry.
- Rationale: the order is fixed, so the payload is stable for the "append only when different" rule.

## R4 Old songs
- Decision: none of the old records is changed. A song in a synced folder gets one new record at its next writable open.
- Rationale: MG-337 already appends a new record when the report changes.
