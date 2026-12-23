# Research: MG-2461

## R1 Where the description lives
- Decision: two new entries `description/archive.json` and `description/README.txt`, listed in the mg.archive/1
  entries with SHA-256 like every entry, accepted by name in inspectArchive's allow list (archive.cpp:252-256).
- Rationale: integrity for free (MG-354 refuses altered or unlisted entries). MG-676 added `renders/` the same way.
- Consequence: programs from before this feature refuse new archives as "unexpected entry", as they refuse archives with
  renders from before MG-676; a newer archive is not promised to open in an older program (MG-354 "newer schemas").
- Alternatives: members inside mgarchive.json (rejected: the manifest would grow with table text and change its schema).

## R2 Table list source
- Decision: read the archived snapshot's tables and columns with the store opener used by inspectArchive (the SQLite
  catalogue through the opened StoreReader is not exposed; plan: `StoreOpener` opens the staged snapshot and a new
  `WorkspaceStore::schemaCatalogue()` virtual with a default "not supported" returns table and column names; the SQLite
  adapter implements it). Meanings come from a fixed table in archive_description.cpp; unknown names get
  "no description yet".
- Rationale: clarification 1; the description must match the file.

## R3 Writer and versions
- Decision: reuse the manifest's MG-2645 `writtenBy` (system, toolchain) plus product version and engine version
  (kEngineVersion) and the snapshot schema version from BackupManifest.

## R4 Open-formats list
- Decision: fixed list: Standard MIDI File format 1 (MIDI Manufacturers Association, "Standard MIDI Files 1.0"),
  JSON (RFC 8259), SQLite database file format version 3 (sqlite.org fileformat2), UTF-8 plain text (RFC 3629), the
  container (APPNOTE.TXT, stored method; with `--compact` (MG-3851) entries use DEFLATE, RFC 1951, and the list then
  names it).
- The table catalogue comes from a new `WorkspaceStore::schemaCatalogue()` virtual (default ws.store.not_supported)
  implemented in src/workspace_qt/sqlite_store.cpp with the driver's table and column lists; src/ has no SQLite catalogue
  reader today.

## R5 Render presence
- Decision: heads = branch heads of the opened song (StoreReader), present = `renders/index.json` names that head with
  its .mid and .notes.json entries; missing otherwise; heads beyond kMaxRenderedHeads are reported as missing with
  reason "over the render limit"; a head with no notes is reported "empty song".
