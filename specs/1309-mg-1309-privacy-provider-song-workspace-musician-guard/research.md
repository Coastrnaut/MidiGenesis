# Research: MG-1309

## R1 Where the shared rule lives
- Decision: `ws::syncFolderComponent(path)` in `durability.h`/`.cpp` (mg_core). It returns the first matching folder
  name or nothing. The quick start calls it, so the warning text can still name the folder.
- Rationale: the workspace layer is the lower layer, and composer already includes workspace headers (quickstart.cpp:12).
- Alternatives: keep two lists, which could drift apart; put the rule in composer, which the workspace layer must not depend on.

## R2 Splitting the path
- Decision: split on `\` and `/` and compare whole folder names in ASCII lower case, as `components()` does today. The
  last component (the file `workspace.sqlite`) is included: it never matches a folder name.
- Rationale: the names match on Windows, macOS and Linux paths alike.

## R3 Warning order and the record
- Decision: `network_location` first, then `sync_folder`. Both are added before the read-only return. The payload keeps
  its keys; only the array gains an entry.
- Rationale: the order is fixed, so the payload is stable for the "append only when different" rule.

## R4 Old songs
- Decision: none of the old records is changed. A song in a synced folder gets one new record at its next writable open.
- Rationale: MG-337 already appends a new record when the report changes.
