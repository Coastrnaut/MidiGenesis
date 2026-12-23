# Feature Specification: MG-1568 Fit view fits the selected clip

**Feature Branch**: `spec/mg-1568-fit-clip` (spec ahead; built later)
**Created**: 2026-12-23
**Status**: Draft
**Input**: Ledger MG-1568 ("piano roll, musician: measure (part 2: piano roll (fit to clip))"). AC-2: Fit view with a clip selected fits the clip, not the whole song. Test backlog.cap_0200.ac02_fit_selected_clip [fail: Fit always shows the whole song.].

## What is there at 5a4c65af3e (refute first)

- The roll's fit view (X) always fits the whole song; Z fits the selected notes' own bounds (src/gui/pianoroll_raster.cpp:1512-1530, MG-418).
- A clip is a track's notes in one region (a section, or the gap between sections), as the arrangement timeline draws them (include/midigenesis/timeline/hierarchy.h:57-77). Nothing in the studio selects a clip as such.
- The test is not registered. Open.

## Clarifications

### Session 2026-12-23

- Q: What is "a clip selected" in the roll? → A: Our reading (reversible default): the roll's selected notes all lie on one track and in one region; that track's notes in that region are the selected clip. Selected notes across two regions or two tracks, or no selection, are not a clip.
- Q: What does fitting the clip show? → A: The region's start to end in time (the clip's region bounds, not only its notes) and the pitch range of all the clip's notes (not only the selected ones), with the same margins as the existing fits.
- Q: Does Z change? → A: No. Z still fits only the selected notes; X fits the clip when there is one, else the whole song as today. The status line says which ("Fit clip: <track>, <region>", where <region> is the section's name or "unsectioned part", or today's whole-song text).

- Q: What happens to playback follow and to the status line when no clip is selected? → A: Like every fit today, fitting the clip counts as manual navigation (MG-428: follow is suspended while playing). With a selection that is not one clip, X fits the song and the status line reads "No single clip selected; showing the whole song".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Fit to the clip I am working on (Priority: P1)

**Independent Test**: cap_0200.ac02 through the main window's roll on a song with three sections.

1. **Given** two notes selected in the second section of the bass track, **When** the musician presses X, **Then** the view's time range equals the second section's bounds and its pitch range covers every bass note in that section.
2. **Given** no selection, **When** X, **Then** the whole song is shown (unchanged).
3. **Given** a selection across two sections, **When** X, **Then** the whole song is shown and the status line reads "No single clip selected; showing the whole song".
4. **Given** a planted fit that always uses the whole song (today's), **Then** scenario 1 fails.

### Edge Cases

- A region longer than the widest zoom allows: the view shows its start and the status line says it does not fit (as the timeline does for the song).
- A song without sections: the whole song is one region, so the clip is the track's whole part.

## Requirements *(mandatory)*

- **FR-001**: X MUST fit the selected clip (region bounds in time, the clip's notes in pitch) when the selection forms one clip.
- **FR-002**: X without a clip and Z MUST behave as today.
- **FR-003**: The test MUST run through the roll as the musician uses it, with a planted whole-song fit that it catches.

## Success Criteria *(mandatory)*

- **SC-001**: the ledger test passes and catches its plant.
- **SC-002**: the existing MG-418 fit tests pass unchanged.

## Assumptions

- The clip reading is ours; if the lead wants a clip selection in the arrangement timeline instead, that is a separate change.
- View state only; no song change. Size: about 1 h.
