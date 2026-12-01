# Feature Specification: MG-573 User quickstart

**Feature Branch**: `573-mg-573-user-quickstart`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-573 User quickstart: Write simple first song, editing, proposal and export walkthrough. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Current native UI screenshots and no obsolete menu names. Preserve existing functionality and approved Round 3 decisions."

**Sequencing divergence**: the formal predecessor chain runs through MG-571 (release readiness gate, not recorded yet)
and MG-572 (workspace format guide, done in this branch). The quickstart consumes no result of MG-571.

## Clarifications

### Session 2026-12-01

Resolved autonomously with documented, reversible defaults; no owner blocker.

- Q: Which proposal path does the quickstart use, given that provider sessions belong to the AI composer guide? → A:
  The composer workbench's offline proposals (View > Composer workbench, Generate proposals, Compare, Approve); no
  provider, no consent step. Provider-backed proposals are linked to MG-575.
- Q: What counts as a "current native UI screenshot"? → A: A PNG named `native-*.png` captured from the running studio
  in the MG-302 capture batch (`.autonomy/evidence/MG-302/`) or committed under `docs/round3/ux/screenshots/`; the
  checker verifies the location, name and PNG signature. Older offscreen dock captures are not used.
- Q: How is "no obsolete menu names" checked? → A: Every bold menu path must exist in the current command map
  (keyboard map plus UX inventory); a path that does not is reported as OBSOLETE; unbolded `Menu > ` text is refused
  as unverifiable.
- Q: Which export does the quickstart teach? → A: File > Guided export... (the export assistant); production MIDI and
  bundle exports are mentioned as alternatives.
- Q: Does the quickstart need a song workspace? → A: No; it explains both save states the page shows (saved as a
  version in a song workspace, or saved to a file with File > Save) and links the workspace format guide.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - First song (Priority: P1)

A new musician opens the studio, describes a song in their own words on the Compose page, creates it offline, listens,
and saves it.

**Why this priority**: the first minutes decide whether people continue; it is the shortest path to value.

**Independent Test**: every control and command named in this part exists in the current studio (UX inventory and
keyboard map) and the flow cites the automated tests that exercise it.

**Acceptance Scenarios**:

1. **Given** a first run, **When** the reader follows part 1, **Then** each named button, key and menu entry exists in
   the current Studio 2.0 shell and the part cites the first-song tests.
2. **Given** playback is unavailable, **Then** the guide says the page offers Open in Edit instead.

---

### User Story 2 - Edit a few notes (Priority: P1)

The musician opens the Edit workspace, picks a track, moves, adds or deletes notes with mouse or keys, and undoes a
change.

**Independent Test**: all keys named appear in the keyboard map; cited tests are registered.

---

### User Story 3 - Review a proposal (Priority: P2)

The musician asks for offline proposals in the composer workbench, compares one with the song, and approves or leaves
it. Nothing is changed until approval; approval is one undoable step.

**Independent Test**: the proposal path names existing commands and cites registered tests; no provider is needed.

---

### User Story 4 - Export (Priority: P2)

The musician exports MIDI files with the guided export, choosing what to write; nothing is overwritten without asking.

**Independent Test**: File menu names exist; cited tests are registered.

### Edge Cases

- Save failure: the page and header say so and point to Edit > Retry save.
- Song open in another window: read-only note.
- No audio output: Listen unavailable; Open in Edit offered.
- A screen without a native capture: the guide shows a "Screenshot pending" placeholder, never a drawing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The quickstart MUST cover, in order: first song, editing, a proposal, export.
- **FR-002**: Every menu path MUST exist in the current command map (keyboard map and UX inventory); a path that no
  longer exists MUST be reported as obsolete by an executable check.
- **FR-003**: Every key named MUST appear in the keyboard map; a key named next to a command MUST equal its default key.
- **FR-004**: Every screenshot MUST be an actual native capture of the current studio (from the MG-302 capture batch or
  the committed UX screenshots named `native-*`); missing screens MUST be marked "Screenshot pending".
- **FR-005**: Each part MUST cite the registered automated tests that exercise it.
- **FR-006**: The guide MUST state that the quickstart works offline and never contacts a provider.
- **FR-007**: The older studio part of the tutorial MUST point to the quickstart instead of describing removed behaviour.
- **FR-008**: Links MUST resolve.

### Non-goals

- AI composer sessions with providers, privacy and architecture (MG-575..MG-577).
- Professional editing depth (MG-574).
- Changing any product behaviour.

## Success Criteria *(mandatory)*

- **SC-001**: 0 obsolete or unknown menu names and 0 undocumented keys reported by the check.
- **SC-002**: 100% of images are native captures; pending placeholders are counted and listed in the report.
- **SC-003**: Each of the 4 parts cites at least one registered test.
- **SC-004**: A reader can complete the four parts in at most 25 numbered steps.

## Assumptions

- Studio 2.0 is the default shell; the classic shell remains behind `--shell=classic` and is not covered.
- The native capture batch (MG-302) lands in main during this work; until then screens stay pending.
- The guide lives at docs/guides/quickstart.md.
