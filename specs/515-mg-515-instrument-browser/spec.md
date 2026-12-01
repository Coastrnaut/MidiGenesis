# Feature Specification: MG-515 Instrument browser

**Feature Branch**: `515-mg-515-instrument-browser`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-515 Instrument browser: Search GM programs, preview pitches and set track instrument. Acceptance: Program changes undoable and revisioned; no stuck preview notes."

**Dependency and workspace seam**: This feature depends on MG-514 (the instrument source) and MG-512 (the shared transport), both done in this branch. The durable workspace service (MG-322+) is being built at the same time. Program changes therefore go through the existing `StudioDocument` undo path as one step for now, and the workspace bridge (MG-327) will turn that same mutation into one revision. Until then, "revisioned" means: one undo step, persisted with the project like every other score edit, and invalidating rendered song audio.

## Clarifications

### Session 2026-11-30

These were resolved autonomously as documented, reversible defaults (worktree agent rules). None of them is an owner approval.

- Q: Should the browser be a new dock or part of the instrument preview dock? → A: A new dock "Instrument browser" (View menu entry), next to the instrument preview. It shares the shared transport and the instrument source. The MG-294 preview keeps its track-phrase audition.
- Q: Does auditioning change the score? → A: No. The audition is a separate one-note composition, and only "Set track instrument" mutates the document.
- Q: How long is a pitch audition? → A: One beat at 120 BPM (0.5 s) plus the voice release. The render ends with the renderer's silent tail, so the last 200 ms are silent.
- Q: What does "revisioned" mean before the workspace exists? → A: One `StudioDocument::apply` step (undo/redo), saved with the project, invalidating the song audio. The MG-327 workspace bridge will commit that same mutation as one revision. This seam is documented in the panel and the plan, and no workspace code is added here.
- Q: May a melodic program be applied to the percussion channel? → A: No. GM1 channel 10 has no melodic programs, so the change is refused with a reason and nothing changes. Drum kits are out of scope.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Find an instrument (Priority: P1)

The musician types "strings", "sax" or "41" and sees the matching General MIDI 1 programs with their number and family. A family filter narrows the list. The list shows the GM program names only. It claims nothing about how a given synth sounds.

**Independent Test**: An empty search shows 128 programs, "sax" shows 4, "41" shows Violin, and the Piano family shows 8.

**Acceptance Scenarios**:

1. **Given** the browser, **When** the musician searches "string ens", **Then** every word must match the name or family, and String Ensemble 1/2 and SynthStrings 1/2 are listed.
2. **Given** a family filter, **When** a search matches nothing in that family, **Then** the list is empty and the status says so.

---

### User Story 2 - Audition a pitch (Priority: P1)

The musician picks a program and a pitch (MIDI note 0–127, shown with its note name) and auditions it through the shared transport with the current instrument source (MG-514). Repeated auditions replace each other. Stopping, another source taking the transport (the song or a candidate), or simply letting the note finish leaves nothing sounding.

**Why this priority**: The acceptance requires no stuck preview notes.

**Independent Test**: Twenty rapid auditions leave exactly one one-note render loaded. Stop produces silence. A full play-out ends in silence and the transport is no longer playing. When the main Play takes over, the browser is told.

---

### User Story 3 - Set the track instrument (Priority: P1)

The musician applies the selected program to a track. That is one undo step, and nothing else in the score changes. A locked track and a track on the GM percussion channel 10 are refused with a reason. The change invalidates the song audio in the transport, so the next Play uses the new instrument.

**Independent Test**: Apply, undo, redo: the program goes from 1 to 43 and back to 1, then to 43 again, and other tracks are unchanged. A locked track and the drum track are refused with no change.

### Edge Cases

- Nothing selected (an empty search): audition and apply are refused with a hint.
- Pitch out of range, an invalid program, a channel out of range: refused (typed codes).
- Applying the program the track already has is a no-op with no undo step.
- The audition plays on the selected track's channel unless that is the percussion channel, in which case it uses channel 1, so a melodic program is never auditioned as a drum kit.
- The track list follows document changes (rename, add, remove, undo).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The browser MUST list all 128 GM1 programs with their 1-based number, name and family, searchable case-insensitively by name or family words or by number, with a family filter.
- **FR-002**: Auditioning MUST render a single note of bounded length with the current instrument source and play it through the shared transport as the instrument-preview owner.
- **FR-003**: No audition may keep sounding: each audition is a finite render, a new audition or another owner replaces it, the browser's stop silences it, and the browser's stop never stops material it does not own.
- **FR-004**: Setting a track instrument MUST be one undoable document step that changes only that track's program. It MUST refuse locked tracks and percussion-channel tracks with a reason.
- **FR-005**: Document mutations MUST go through the shared document mutation path (one place to swap in the workspace bridge, MG-327). The browser holds no copy of the score.
- **FR-006**: Every control MUST have an accessible name and be reachable by keyboard. Enter on a result auditions it.
- **FR-007**: The catalogue, search, audition composition and set-instrument rule MUST be Qt-free.

### Key Entities

- **GM program**: number 0–127, name, family 0–15 and family name.
- **Pitch audition**: program, channel, pitch, velocity and length (default one beat at 120 BPM).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Search results are exact for the fixture queries (all = 128, "sax" = 4, "piano" = 8, "41" = Violin, family Bass = 8).
- **SC-002**: After stop, after preemption and after a full play-out, the next transport read is 100% silent samples. The last 200 ms of every audition render are silent.
- **SC-003**: Applying an instrument adds exactly one undo step. Undo restores the score exactly.
- **SC-004**: 100% of the browser's controls have accessible names (UX inventory, 0 unnamed).

## Assumptions

- Names are the GM1 program names already used by production MIDI export. No sound data is involved.
- Real speaker audition stays owner-pending. Tests use logical playback.
- Non-goals: bank select/GM2 variations, SoundFont preset browsing, drum kit selection, favourites.
