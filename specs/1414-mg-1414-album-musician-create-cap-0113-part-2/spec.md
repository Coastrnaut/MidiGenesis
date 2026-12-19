# Feature Specification: Album panel in the studio

**Feature Branch**: `feat/w1-g027-album` (spec folder `specs/1414-mg-1414-album-musician-create-cap-0113-part-2`)

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-1414 (album, musician: create, CAP-0113 part 2). AC-2: The studio window has an album panel that lists the
album's tracks in order and offers create, add track, order, check and export; export from the panel writes the same
bundle files with the same hashes as `studio album export`. Test gui.album_panel.export_matches_cli [fail: The panel
lists albums but has no export, or its export differs from the CLI bundle.]

## Clarifications

### Session 2026-12-18

Autonomous run: each answer is the recommended reversible default (owner rule 2026-12-04), recorded as a lead-reviewable
decision.

- Q: How does the panel make sure its export equals the CLI bundle? → A: Every panel action runs the same studio command
  (`album create`, `album add-track`, `album order`, `album check`, `album export`) through the shared command code on
  the project the studio has open; the panel has no export code of its own.
- Q: Which inputs does the panel take? → A: Album title and keys (create), an MGL plan path and a track id (add track),
  an export folder (export). Order stores the proposed order (the command's apply). Check shows the outcome (guards,
  not quality).
- Q: What does the panel show without a song workspace? → A: A line saying the album needs an open project; every action
  reports the same and changes nothing.
- Q: Is the panel docked in the studio window in this feature? → A: Yes (revised 2026-12-19 on the coordinator's ruling;
  the first answer, "No, left to the lead's integration step", is superseded because the AC names the studio window).
  It is the dock `dockAlbum` (View > Panels > Album, bottom area, Arrange page, Professional level), with its panel help,
  shell layout and levels entries, IA catalogue item, generated panel reference and the MG-1074 before-list updated in
  the same change, each with a version note.
- Q: How is "same hashes" tested? → A: Panel export into one folder; then, with the project closed, the real
  `midigenesis_ws studio album export` into another; the file names, the bytes of every bundle file and the hashes in
  both results must match.

## User Scenarios & Testing *(mandatory)*

The user is the musician building an album in the studio rather than on the command line.

### User Story 1 - Build and export an album from the panel (Priority: P1)

**Why this priority**: it is AC-2.

**Independent Test**: on a scratch project, create an album, add two tracks, order, check and export from the panel;
the CLI export of the same project gives the same bundle.

**Acceptance Scenarios**:

1. **Given** an open project without an album, **When** the musician creates one (title, keys), **Then** the panel shows
   the album with no tracks.
2. **Given** the album, **When** two MGL plans are added as tracks, **Then** the panel lists them in album order with
   number, title, id, key, tempo and slot.
3. **Given** the tracks, **When** order and check run, **Then** the order is stored and the check outcome is shown.
4. **Given** the album, **When** the musician exports to a folder, **Then** the folder holds the same files, bytes and
   hashes as `studio album export` of the same project.
5. **Given** a refused action (for example an export folder inside the project), **Then** the panel shows the refusal
   code and message and nothing is written.

### Edge Cases

- No song workspace: a message, no action.
- A track without music yet (planned) is listed with "no music yet".
- Every widget has a spoken name and is reachable by keyboard.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The panel MUST list the album's tracks in album order, refreshed after every action and document change.
- **FR-002**: The panel MUST offer create, add track, order, check and export, each running the matching studio album
  command on the open project.
- **FR-003**: Export from the panel MUST write the same bundle files with the same hashes as `studio album export`.
- **FR-004**: Refusals MUST be shown with their code and message; the panel never changes the album on a refusal.
- **FR-005**: Every control MUST have an accessible name and keyboard access.
- **FR-006**: The music core stays free of the user-interface library; the panel lives in the studio layer.
- **FR-007**: The panel MUST be docked in the studio window as `dockAlbum`, reachable from View > Panels > Album, and listed
  in the IA catalogue, panel help, shell layout and levels like the other docks. Docked, it acts on the open document's song workspace
  (the edge case above applies when none is open).

### Key Entities

- **Album panel**: track list, inputs, five actions, result line.

## Success Criteria *(mandatory)*

- **SC-001**: The panel lists 2 of 2 added tracks in album order.
- **SC-002**: The panel export and the CLI export have identical file names, bytes (every bundle file) and hashes.
- **SC-003**: A refused export is shown as refused and writes nothing.

## Assumptions

- The album commands (MG-683 family) are used as they are.
- Carried rows not in scope: MG-1421 AC-3/AC-4 (percentile and palette marks in the panel; arc deciding pair) and
  MG-1423 AC-3 (low-energy order profile).
