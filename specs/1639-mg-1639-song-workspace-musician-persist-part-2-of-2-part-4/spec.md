# Feature Specification: A moved portable archive opens offline with every linked asset

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1639 (ledger AC-4, source CAP-0229, owner-start): "An archive moved to another folder opens offline with
every linked asset." Test `backlog.cap_0229.ac04_moved_archive_opens_offline`. Fail: an asset is looked up at the old
path and is missing.

Reading used (smallest testable): a "linked asset" is a file the person declared for the portable archive with its
licence (MG-353 archive assets). Already on main: export packs each asset by name, import copies it into the new
song's `assets` folder with a licence listing (MG-354), and a moved archive without assets imports byte-identical
(MG-567, `test_fault_archive_portability`). Missing: proof with assets when the archive was moved and the original files
are gone, and a way for the opened song to list its assets and say whether each one is present and intact, by name
only, never by the folder they came from.

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: How is "intact" decided? → A: The file's SHA-256 equals the fingerprint the archive recorded for it (the licence
  listing written at import keeps it); a size or content difference is `changed`.
- Q: Is the asset list a command-line command too? → A: No. It is a library call used by the acceptance check (and later
  by the studio); a command would be a separate public change.
- Q: Does listing ever repair or re-copy a missing asset from the archive? → A: No. It only reports; the person can
  import the archive again into a new folder.
- Q: What counts as "the source folder" for the no-path check? → A: The folder the song was exported from and the
  folder each asset file was read from, in both slash spellings.

### Session 2026-12-31 (research's sentences, QUM; checked against today's import code)

- Q: What does an absent listing prove? → A: Only that none was found in this folder; the song may have had assets that were
  lost with the folder (FR-004).
- Q: Is a file that can't be read a changed one? → A: No, that would claim something nobody saw; it is `unreadable` (FR-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The moved archive opens with every asset (Priority: P1)

A musician exports a song with two licensed files (a rendered take and a notes sheet), copies the archive to another
folder (or another computer), and the original folder is gone. Opening the archive in the new place, with no network,
gives the song and both files, each matching what was exported.

**Why this priority**: it is the acceptance.

**Independent Test**: export with two assets, move the archive, delete the source folder and the asset files, import
into a new folder, and list the assets: both present and intact.

**Acceptance Scenarios**:

1. **Given** an archive with two assets exported from folder A, **When** it is moved to folder B and folder A is
   deleted, **Then** importing it into folder C gives a song whose asset list shows both assets present and intact.
2. **Given** the imported song, **When** its stored records and listing are read, **Then** none of them names folder A
   or the original asset file paths.
3. **Given** the import, **When** it runs, **Then** no network connection is made (the path has no network object).

---

### User Story 2 - A missing or changed asset is named (Priority: P2)

If an asset file in the opened song's folder was later removed or changed, the asset list names it as missing or
changed instead of silently looking elsewhere.

**Why this priority**: the named failure is a silent lookup at the old path.

**Independent Test**: remove one imported asset file and change another; the list reports one missing and one changed,
and neither is looked up anywhere else.

**Acceptance Scenarios**:

1. **Given** an imported song whose `render.wav` was deleted, **When** its assets are listed, **Then** `render.wav` is
   reported missing.
2. **Given** an imported song whose `notes.txt` was edited, **When** its assets are listed, **Then** `notes.txt` is
   reported changed (its content no longer matches the recorded fingerprint).

### Edge Cases

- An archive with no assets: the list is empty and the import is as today.
- An asset whose name differs from another only in letter case: refused at export (unchanged rule).
- A song folder that was not imported from an archive (no licence listing): the list is empty with a note.
- A damaged licence listing: reported as unreadable; nothing is guessed.
- Moving the imported song folder itself: the list still works, because assets are found relative to the song folder.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Importing a moved archive MUST give every declared asset in the new song's assets folder with the same
  content as exported.
- **FR-002**: Nothing the import writes (song records, events, licence listing) MAY contain the source folder or the
  original asset paths.
- **FR-003**: The song MUST be able to list its assets: name, licence, and state `present`, `missing`, `changed` or `unreadable`,
  found only by name relative to the song folder. A file that exists but can't be read is reported as unreadable, not as
  changed.
- **FR-004**: When the listing is absent, the list is empty and the note says: no asset listing was found in this song's
  folder. It never says that the song had no assets. A damaged listing gives the state `unreadable` and no
  guessed entries.
- **FR-005**: Import and listing MUST make no network connection and read nothing outside the archive and the song
  folder.
- **FR-006**: Stored songs and archives written before this feature MUST import and open unchanged.

### Key Entities

- **Asset entry**: name, licence, recorded fingerprint (from the archive), state (present, missing, changed, unreadable).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 assets are present and intact after the moved import with the source folder deleted.
- **SC-002**: 0 occurrences of the source folder or asset source paths in the imported song folder's files. The
  search covers forward slashes, backslashes and backslashes doubled as in JSON.
- **SC-003**: Of three assets, one deleted, one edited and one held shut, 1 is reported missing, 1 changed and
  1 unreadable. One changed file keeps its length.
- **SC-004**: An archive with no assets imports with the same result as before this feature.

## Assumptions

- The archive and import code of MG-353/354 is reused unchanged in format; no manifest or record field is added.
- The person sees the list through MG-2461 AC-3, which calls this check. This feature is the library check only, and its
  ledger text says so.
- Song kinds: workspace songs only (a classic `.mgproj` file has no portable archive).
