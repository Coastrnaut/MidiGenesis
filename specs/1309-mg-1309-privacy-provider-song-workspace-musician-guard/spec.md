# Feature Specification: Warn when a song workspace sits in a synced cloud folder (MG-1309)

**Feature Branch**: `feat/spec-ahead-7` (spec-ahead; no new branch)
**Created**: 2026-12-22
**Status**: Draft
**Input**: CAP-0023 AC-1: "warn project synced cloud folder: event lists sync_folder and studio shows warning". Test
`backlog.cap_0023.ac01_warn_project_synced_cloud_folder`; planted fault: the durability event skips the sync-folder step.

## Clarifications

### Session 2026-12-22

- Q: Which path is checked: the path as typed or the full path the song is opened from? → A: The full (absolute) database path the open uses, every folder from the drive or share root down; a song under `C:\Users\me\OneDrive\Documents\Songs` counts.
- Q: Does the studio show the warning at every open, or only once? → A: Replaced on 2026-12-31, see below.
- Q: Do other readers (CLI, MCP) show the warning in this feature? → A: No; they can read the record. Only the record (US1) and the studio warning (US2) are in scope.

### Session 2026-12-31

- Q: Who shows the studio warning? → A: MG-1315, which is built: one notice per song and session, from the same path rule. This feature adds no second notice; the earlier answer "at every open" gives way to it.
- Q: Where does the one rule for folder names live? → A: In the shared location rule that MG-1315 and the new-song quick start already use; no second list.
- Q: What if the song is named by a relative path? → A: The full path is judged, so a song opened from inside a synced folder counts.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The song's record says it sits in a synced folder (Priority: P1)

A musician opens (or creates) a song whose folder is inside a OneDrive, Dropbox, Google Drive, iCloud Drive or Box
folder. Sync clients copy a live song database while it is being written, which can damage it. Today only the new-song
quick start warns about this; opening an existing song in such a folder records nothing and shows nothing. The song's
durability record must say the song sits in a synced folder.

**Why this priority**: the record is what every later view (studio, CLI, support report) reads; without it nothing can warn.

**Independent Test**: open a song workspace whose path contains a folder named `OneDrive`; the latest durability record of
that song lists `sync_folder` among its warnings; the same song at a local path lists no such warning.

**Acceptance Scenarios**:

1. **Given** a song folder inside a folder named `OneDrive`, `OneDrive - Contoso`, `Dropbox`, `Google Drive`,
   `iCloud Drive`, `iCloudDrive` or `Box` (any letter case), **When** it is opened for writing, **Then** the durability
   record lists `sync_folder`.
2. **Given** the same song moved to a local folder, **When** it is opened, **Then** a new durability record without
   `sync_folder` is written and the earlier records stay unchanged.
3. **Given** a song on a network share inside a synced folder, **When** it is opened, **Then** both `network_location` and
   `sync_folder` are listed, in that order.
4. **Given** a read-only open of a song in a synced folder, **When** it is opened, **Then** the open's report lists
   `sync_folder` and nothing is written to the song.
5. **Given** the sync-folder step is skipped (planted fault), **Then** the test fails.

---

### User Story 2 - The studio shows the warning when the song opens (Priority: P2, met by MG-1315)

When the opened song's durability record lists `sync_folder`, the studio shows one warning: the folder name, why it is a
risk, and what to do ("prefer a local folder and archive export"). The song still opens and works normally.

**Why this priority**: it is what the musician sees. MG-1315 shows it, once per song and session, from the same path rule as the record.

**Independent Test**: open a song in a `Dropbox` folder in the studio (offscreen); one warning naming `Dropbox` appears
in the notification area; the song is editable; a song at a local path shows no warning.

**Acceptance Scenarios**:

1. **Given** the record lists `sync_folder`, **When** the song opens in the studio, **Then** one warning is shown (once per session) and
   the song opens normally.
2. **Given** a local song, **When** it opens, **Then** no sync warning is shown.

### Edge Cases

- A folder whose name only contains a sync name (`My Dropbox notes`, `Boxes`) is not a synced folder: whole folder
  names only, as the quick start's rule today.
- The check reads the path text only; it never asks the sync client, the operating system or the network.
- The record holds no path and no folder name (the MG-337 payload rule): only the warning code.
- A song opened in a synced folder and reopened unchanged writes no further record (the MG-337 "append only when the
  report differs" rule).
- The new-song quick start keeps its existing warning text and code (`composer.location.sync_folder`), and uses the same
  list of folder names.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The durability report of every song open MUST list the warning `sync_folder` when any folder in the full
  database path the open uses is a synced cloud folder by the rule of FR-002, and MUST NOT list it otherwise.
- **FR-002**: A synced cloud folder is a whole path folder whose name, in any letter case, is `OneDrive`, starts with
  `OneDrive - `, or is `Dropbox`, `Google Drive`, `iCloud Drive`, `iCloudDrive` or `Box`. This one rule is shared with
  the new-song quick start, so both name the same folders.
- **FR-003**: The durability record written at a writable open MUST carry the warnings in order (`network_location`
  first, then `sync_folder`), without the path or folder name.
- **FR-004**: Records already stored MUST stay unchanged; a song whose report changes gets one new record at its next
  writable open, as for any other change today. Songs and projects replay unchanged: no musical data is read or written.
- **FR-005**: The warning MUST NOT block, slow or change the open, the save path or any later edit.
- **FR-006** (met by MG-1315): when the opened song's report lists `sync_folder`, the studio MUST show one warning
  naming the risk and the advice (archive export) once per song and session, with nothing stored about it
  having been seen, and nothing for a local song. The record and the notice MUST judge a path by the same rule.
- **FR-007**: Tests use temporary folders on the local disk only; no network, provider, or spend.

### Key Entities

- **Durability report** (MG-337): class, engine modes and a list of warnings; this feature adds the warning code
  `sync_folder`.
- **Durability record**: the song's stored "durability verified" event holding the report without a path.

## Success Criteria *(mandatory)*

- **SC-001**: For the 7 sync folder names of FR-002 (plus a lower-case variant), 8 of 8 opens list `sync_folder`; for
  4 look-alike names (`My Dropbox notes`, `Boxes`, `OneDriveX`, a local folder) 0 of 4 do.
- **SC-002**: The song's latest durability record lists `sync_folder` after an open in a synced folder, and the planted
  fault (the step skipped) makes the test fail.
- **SC-003**: Opening a local song writes a record byte-identical to the one written before this change.

## Assumptions

- The new-song quick start's current list of 7 folder names is the agreed list; MG-1315 holds it as
  the one shared rule, and this feature neither adds nor removes a name.
- Mac and Linux paths with these folder names (for example `~/Dropbox`) count the same way; the check is text only.
- No metric registry rows. No provider calls. No new text: the studio warning is MG-1315's.
