# Feature Specification: MG-554 Professional workflow

**Feature Branch**: `worktree-agent-ad2e94b6b074f298b` (spec directory `554-mg-554-professional-workflow`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-554 Professional workflow: Test layered edits, shortcuts, select region, request change, compare and export. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: All edits shared revision, no accidental inactive-track changes. Preserve existing functionality and approved Round 3 decisions."

**Context**: An experienced musician works mostly with the keyboard in the Edit workspace: edits notes on several
tracks of the layered piano roll, switches the active track, marks a region and asks the AI composer for a change
there, compares an alternative and exports production MIDI. The Round 3 promises tested here are that every edit goes
into the one shared revision history of the song (no competing copy) and that an edit never changes a track that was
not the active (editable) track when it was made. The journey runs on the MG-552 harness; results are scripted
automation of the UI, not a usability result.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. No owner blocker identified.

- Q: How is "shared revision" observed? → A: After each edit the active branch is unchanged, its newest history entry is a new version and the entry below it is the head before the edit (one chain, no fork); the shown version token equals the committed token, and a second reader of the workspace sees the same song.
- Q: What counts as an inactive-track change? → A: Any difference (note added, removed or changed, or track settings) in a track other than the one that was active when the edit was made, comparing the song before and after that edit by stable ids.
- Q: Does the region request count as an edit? → A: No: it stores an instruction only; the oracle requires no new version and an unchanged song.
- Q: What happens when the comparison cannot run? → A: The step records the studio's refusal as an error (the run fails) unless the refusal is the documented plan detachment after manual edits, which is the studio's intended behaviour; then the step is an expected refusal with the reason, and acceptance is unaffected.
- Q: Which export? → A: File > Export production MIDI into a folder; oracle: at least one .mid file written, song and version count unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Layered edits with shortcuts (Priority: P1)

The musician edits a note on the active track, switches the active track with the keyboard, edits a note there, and
each edit becomes the next version of the same branch; no inactive track changes.

**Independent Test**: The journey's oracles compare each version with the previous one: exactly the active track at
the time of the edit changed, and the versions form one chain on the active branch.

**Acceptance Scenarios**:

1. **Given** a song with several tracks in the Edit workspace, **When** the musician selects a note of the active track
   and transposes it, **Then** one new version exists and only that track changed.
2. **Given** that version, **When** the musician makes the next track active with the keyboard and edits a note there,
   **Then** another version follows on the same branch and only the new active track changed.

---

### User Story 2 - Region request, compare and export (Priority: P1)

The musician marks bars in the AI composer's region instructions, writes a change request, shows the exact scope and
saves the request (nothing is sent, the song does not change); generates and compares an alternative; exports
production MIDI files.

**Independent Test**: Oracles: the request is stored and listed, the song is unchanged by it; the comparison names
differences; the exported files exist and the song and its versions are unchanged by the export.

**Acceptance Scenarios**:

1. **Given** the edited song, **When** a region request is saved, **Then** it is listed as saved and no version is added.
2. **Given** the song, **When** production MIDI is exported, **Then** MIDI files appear in the chosen folder and the song
   is unchanged.

### Edge Cases

- No note of the active track is visible: the musician fits the song (shortcut) before selecting.
- The alternative cannot be generated because manual edits detached the plan: recorded as the step's actual outcome
  (error with the studio's reason), never hidden.
- Candidate comparison panels not in the shell: recorded as a gap (MG-511).
- An unexpected dialog or a network object fails the run.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Journey `professional` MUST run in the Studio 2.0 shell on a song workspace with at least three tracks
  prepared untimed.
- **FR-002**: It MUST perform two note edits on two different tracks using shortcuts for workspace switch, active
  track switch, fit and transpose, recording each edit's active track.
- **FR-003**: After each edit an oracle MUST check: one new committed version on the same branch whose parent is the
  previous head (shared revision chain) and changes only in the track that was active.
- **FR-004**: It MUST save a region change request through the AI composer's region instructions (bars typed, request
  typed, scope shown, saved) and check that it is listed and the song unchanged.
- **FR-005**: It MUST generate, compare and accept an alternative through the composer workbench when the studio
  allows it, and record the studio's reason as an error otherwise; the candidate comparison panels are a gap (MG-511).
- **FR-006**: It MUST export production MIDI through the File menu into a folder and check that files exist and the
  song and version count are unchanged by the export.
- **FR-007**: The acceptance records `shared_revision` and `no_inactive_track_change` MUST be met, not met or gap per
  run; the report counts keyboard chords separately from pointer clicks.

### Key Entities

- **Edit record**: step, active track, version before, version after, tracks changed.

## Success Criteria *(mandatory)*

- **SC-001**: Both acceptance conditions are met in every recorded run.
- **SC-002**: Every edit adds exactly one version to the active branch, and the chain has no fork.
- **SC-003**: The region request and the export change no music and add no version.
- **SC-004**: Counts identical across runs; the checker accepts the record.

## Assumptions

- The song used is the composer workbench fixture plan's song (three tracks), so the comparison step has a plan;
  manual edits may detach that plan, which the journey reports as it happens.
- Export production MIDI asks for a folder with the studio's folder dialog; the journey points the dialog at the run's
  output folder (documented, not counted).
- Non-goals: provider calls (the request is only saved), audio export, participant studies.
