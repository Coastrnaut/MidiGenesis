# Feature Specification: Shorten a song with a preview that keeps the peak

**Feature Branch**: `feat/g-pianoroll-2`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-3778 (split by the lead from MG-1565 AC-5 under cycle-time rule 7; CAP-0198; actor musician; artifact piano
roll). AC-5: Before a song is shortened, the studio lists the bars and roles that will be removed and keeps the chosen
peak section. Test `backlog.cap_0198.ac05_shorten_preview_lists_removed_bars` (fail: Bars are removed before the list is
shown, or the peak is cut).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what a shorter song loses before it happens (Priority: P1)

A musician has a 48-bar song and wants a 32-bar version. They give the target length and say which section is the
peak (by default the most energetic one). The studio proposes which whole sections to drop, never the peak, and lists
exactly which bars go, which sections go, and which tracks (with their roles) lose how many notes. Nothing changes until
the musician accepts. Accepting applies exactly what was listed, as one undo step.

**Why this priority**: shortening by hand means many section deletes and no overview of what is lost.

**Independent Test**: plant a song with intro, verse, chorus (the peak), verse, chorus, outro; ask for a shorter
length; check the list, check the song is unchanged after the preview, then accept and check the result and one undo.

**Acceptance Scenarios**:

1. **Given** a song longer than the target, **When** the musician asks for the preview, **Then** the studio lists the
   removed bars (1-based ranges), the removed sections and each affected track with its role and the number of notes it
   loses, and the song is unchanged.
2. **Given** the preview, **When** it is accepted, **Then** the song is exactly the previewed result, the peak section
   is still there with all its notes, and one undo restores the song.
3. **Given** the song changed after the preview, **When** the musician accepts, **Then** it is refused
   (`shorten.stale_preview`) and nothing changes.
4. **Given** a target that cannot be reached without removing the peak, **When** the preview is asked, **Then** it is
   refused (`shorten.cannot_reach`), naming the shortest length that keeps the peak.

### Edge Cases

- Target length at or above the song's length: refused (`shorten.already_short`).
- No sections in the song: refused (`shorten.no_sections`).
- A peak index that does not exist: refused (`shorten.bad_peak`).
- A locked section is never removed or moved, so only sections after the last locked section can go; if those are not
  enough, `shorten.cannot_reach`.
- A section removal that section editing refuses (for example a locked note or a meter change after the cut) is
  reported with that reason (`section.*`) and nothing changes.
- Removing whole sections may leave the song shorter than the target (sections are not cut in the middle); the list says
  the resulting length.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST compute a shorten preview from a target length in bars and a peak section (default: the
  section with the highest energy, the first one on a tie) without changing the song.
- **FR-002**: The preview MUST remove whole sections only, never the peak, never a locked section and never a section
  before a locked one (a locked section may not move), choosing first
  sections whose label repeats an earlier section's label (latest first), then the other sections (latest first),
  until the song is at most the target length.
- **FR-003**: The preview MUST list the removed bars as 1-based inclusive ranges of the original song (ascending,
  adjacent ranges merged), the removed
  sections (label and bars), and each track that loses notes with its name, its role and the count of notes removed.
- **FR-004**: The preview MUST state the length before and after, in bars, where a song's length is the larger of the
  end of its last section and the bar holding the end of its last note.
- **FR-005**: Accepting MUST apply exactly the previewed result, only when the song is unchanged since the preview
  (`shorten.stale_preview` otherwise), as one undo step.
- **FR-006**: The peak section MUST be present after accepting, with the same bars count and the same notes (moved in
  time only).
- **FR-007**: Refusals (`shorten.bad_peak`, `shorten.no_sections`, `shorten.already_short`, `shorten.cannot_reach`,
  section-editing refusals) MUST leave the song unchanged and name the reason.
- **FR-008**: The studio's section inspector MUST offer the shorten preview (target length, peak, Preview, Accept) and
  show the list before Accept is enabled.
- **FR-009**: Any change to the song after a preview MUST discard the preview in the inspector (Accept disabled, the
  summary says the preview is out of date).

### Key Entities

- **Shorten request**: target length in bars, peak section.
- **Shorten preview**: the song fingerprint it was made from, removed sections, removed bar ranges, per-track losses
  (name, role, notes), length before and after, the resulting song.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the acceptance test the preview lists every removed bar range and every losing track, and the song's
  content is byte-identical before and after the preview.
- **SC-002**: After accepting, 0 notes of the peak section are lost and its bar count is unchanged.
- **SC-003**: One undo restores the song byte-identically.
- **SC-004**: Each refusal case leaves the song byte-identical.

## Clarifications

### Session 2026-12-20

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: What is a "role" in the list? → A: The track's role (melody, bass, drums, ...) next to its name, for example
  "Bass (bass): 12 notes".
- Q: Which sections are removed first? → A: Repeats of an earlier label (latest first), then the rest (latest first);
  the peak and locked sections never. The musician can change the peak or the target and preview again.
- Q: Where does the musician do this? → A: In the section inspector beside the section editing controls; the song
  length and the list are text, readable by screen readers.
- Q: How is the song's length in bars measured? → A: The larger of the end of the last section and the bar holding the
  end of the last note (1 bar minimum), so trailing notes after the last section count.

## Assumptions

- Section deletion (MG-1160) is reused for each removed section, so locks, meter and harmony rules are the same.
- Bars after the first removed bar have one meter (the section-editing rule `section.meter_varies`).
- Dependency: MG-1565 is the parent id (listed as predecessor by the split); nothing in it blocks this work.
