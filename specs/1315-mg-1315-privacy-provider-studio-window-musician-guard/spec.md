# Feature Specification: Synchronised-folder warning on open, once per song, with archive-export guidance (MG-1315)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1315-mg-1315-privacy-provider-studio-window-musician-guard`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1315 (ledger source CAP-0029, units R-B-0028, RR03-0001; actor musician; artifact studio window; guard;
nearest MG-550, MG-404; scheduling group R7-G025), started under owner decisions 311 and 323. Acceptance (ledger, no AC
labels): "Open synced project twice, then a different project. Check warning frequency and usable archive-export
guidance. Plant repeated warning on every selection." Source CAP-0029 row 1 (closing-tally c-allocation-draft.tsv at 201f05e57): "warn
project synced cloud folder", expected "warning shown once with archive export hint", test
`backlog.cap_0029.ac01_warn_project_synced_cloud_folder`.

**Reading**: the smallest testable reading. When a new song is created in a synchronised folder or on a network share,
the location check already warns (`composer.location.sync_folder`, `composer.location.network_share`) and names archive
export. Opening an existing song from such a place gives no warning today. This feature warns when such a song is
opened in the studio window, once per song per studio session, again for a different song, and the warning tells the
musician exactly which menu action makes the safe portable copy.

Song kinds covered: song workspaces (song folders with a live song database). Classic `.mgproj` files are not covered:
they are single files saved whole, hold no live database, and the portable archive is not offered for them, so the
guidance would not be usable. The warning is advice only: it blocks nothing, locks nothing and changes no region lock
(hand edits in a classic `.mgproj` skip region locks until MG-3928; nothing here changes that).

Terms:

- **Synchronised folder**: a folder whose path contains a component the studio knows as a sync client folder
  (OneDrive, "OneDrive - ...", Dropbox, Google Drive, iCloud Drive, iCloudDrive, Box; compared without letter case),
  the same list the new-song location check uses.
- **Network share**: a path that starts with a network share prefix (`\\server\share`).
- **Studio session**: one run of the studio window, from start to close.
- **Opening a song**: any way the studio window attaches a song workspace: the recent-songs list on the start screen,
  the workspace folder given when the studio starts, and a song just created by the new-song wizards. Each of them ends
  in the same "song opened" event of the studio, which is where the warning is decided.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Where does the warning appear: a dialog the musician must close, or a notice? → A: A Warning notice in the studio's
  notice center (the banner and the notice list, where save and export notices already appear), never a modal dialog, so
  opening is never blocked (FR-007).
- Q: Does the notice offer the export itself? → A: Yes, one notice action "Export Portable Archive..." that runs the same
  File menu action; nothing is exported until the musician chooses a target in that action's own dialog.
- Q: How is "once" counted when the notice center merges repeated notices with the same key? → A: By posts: the studio
  posts the warning at most once per song per session, so the notice's repeat count stays 1; a second post (count 2) is
  the planted defect the test rejects.
- Q: Can the musician silence the warning for good? → A: No; the memory lasts one session (FR-008); dismissing the notice
  only resolves it, as for any notice.
- Q: Is a mapped network drive letter (for example `Z:`) a network share? → A: No; only a share prefix (`\\server\share`)
  counts, the same rule as the new-song check (FR-005); asking the operating system about drive types is out of scope.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Warned once when opening a song kept in a synchronised folder (Priority: P1)

A musician opens a song kept in their OneDrive folder. The studio says once that syncing a live song can damage it and
that File > Export Portable Archive makes a safe copy to move or share. Opening the same song again in the same session
does not repeat it; opening a different song from a synchronised folder warns again for that song.

**Why this priority**: it is the whole acceptance; a warning repeated on every open is noise people learn to ignore, and a
warning without a usable next step does not protect the song.

**Independent Test**: `backlog.cap_0029.ac01_warn_project_synced_cloud_folder` (planted paths, no real sync client) and the studio
window test `test_mg1315_synced_open_notice`.

**Acceptance Scenarios**:

1. **Given** a song workspace in `<tmp>/OneDrive/Songs/A`, **When** the musician opens it, **Then** exactly one warning
   appears, naming the folder (`OneDrive`) and the action File > Export Portable Archive.
2. **Given** the same session, **When** the musician opens song A again (any way of opening), **Then** no new warning
   appears (still 1 in total).
3. **Given** the same session, **When** the musician opens a different workspace `<tmp>/Dropbox/B`, **Then** one new
   warning appears for B (2 in total).
4. **Given** a workspace in an ordinary local folder, **When** it is opened, **Then** no warning appears.
5. **Given** a workspace on a network share, **When** it is opened, **Then** one warning appears that names the network
   share and the same action.
6. **Given** a classic `.mgproj` file in a synchronised folder, **When** it is opened, **Then** no warning appears.
7. **Given** a planted studio that warns on every open, **When** the test opens song A twice, **Then** the test rejects
   it (2 warnings where 1 is required).
8. **Given** a new studio session, **When** song A is opened, **Then** it warns again once (the memory lasts one
   session only).

### Edge Cases

- The same workspace reached by two spellings (trailing separator, different letter case on Windows, `/` versus `\`):
  counted as the same song.
- A path that has both a synchronised component and a network share prefix: one warning, naming the synchronised folder.
- A song that fails to open: no warning (nothing was opened).
- A folder whose name merely contains a sync word (for example "MyDropboxIdeas"): not a synchronised folder; only whole
  path components match, as in the new-song check.
- The warning text names an action that exists in the File menu; if that action is ever renamed the test fails.
- A song just created in a synchronised folder by a new-song wizard: the wizard's own location warning stays as it is,
  and the studio posts its notice once for the new song (its first open), so the export action is offered there too.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a song workspace is opened in the studio window and its folder path has a synchronised-folder
  component or is on a network share, the studio MUST show one warning.
- **FR-002**: The studio MUST NOT show that warning again for the same workspace in the same studio session, however it
  is opened again.
- **FR-003**: A different workspace in such a place MUST get its own warning.
- **FR-004**: The warning MUST name the place (the synchronised folder's name, or "network share") and the File menu
  action "Export Portable Archive" as the safe way to move, back up or share the song, and say to keep the live song on
  a local disk.
- **FR-005**: Synchronised-folder and network-share detection MUST use the same rules as the new-song location check, so
  the two never disagree.
- **FR-006**: Classic `.mgproj` files and songs that fail to open MUST NOT be warned about.
- **FR-007**: The warning MUST NOT block, delay or change the open, the song, its region locks or any setting; it is
  posted as a Warning notice in the studio's notice center (never a modal dialog) with one action that runs File >
  Export Portable Archive, and stays readable there.
- **FR-008**: The memory of warned songs MUST last one studio session only and MUST NOT be stored anywhere.
- **FR-009**: Tests MUST use planted folders only; no real sync client, network share or network connection.

### Key Entities

- **Location warning**: place kind (synchronised folder or network share), place name, the song's folder path, the
  guidance text.
- **Warned-songs memory**: the set of song folders already warned about in this session, compared by normalised path.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Opening song A twice and then song B (both in synchronised folders) gives exactly 2 warning notices, one
  per song, each posted once (repeat count 1).
- **SC-002**: 100% of warnings name the place and the "Export Portable Archive" action that exists in the File menu.
- **SC-003**: A planted studio that warns on every open is rejected by the test (1 of 1).
- **SC-004**: Local folders and classic `.mgproj` files give 0 warnings.

## Assumptions

- "Selection" in the acceptance means choosing a song to open (the recent list's Open, a started workspace folder);
  merely highlighting an item in the recent list opens nothing and warns about nothing. File > Open and the library
  open classic `.mgproj` files and bundles, which are not covered.
- "Usable archive-export guidance" means naming the existing File > Export Portable Archive action (MG-353), which works
  for song workspaces. The notice does not name the way back in (File > Import Portable Archive as New Workspace...).
- The new-song location check (composer quick start) keeps its own warnings unchanged.
- No sync client is detected by asking the operating system; only path components are matched (as today).
- This is not a provider or network feature: nothing is sent, no consent or budget is involved.
