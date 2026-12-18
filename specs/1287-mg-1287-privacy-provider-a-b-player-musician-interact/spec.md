# Feature Specification: A/B player passage audition within the render memory limit

**Feature Branch**: `feat/w1-g001-provider` (group branch; spec folder `1287-mg-1287-privacy-provider-a-b-player-musician-interact`)

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: "MG-1287 Privacy/provider: A/B player, musician: interact. AC-1: audition section local render
within memory budget: selected passage auditioned; peak and steady memory reported. Test
backlog.cap_0001.ac01_audition_section_local_render_within [fail: planted: a/b-player where the audition section local
render within memory budget step is skipped, so 'selected passage auditioned; peak and steady memory reported' does not
hold]."

## Clarifications

### Session 2026-12-18

Autonomous run (lead brief: documented defaults, no owner questions).

- Q: Is a passage exactly at the memory limit allowed? → A: Yes; only a passage strictly larger than the limit is
  refused (FR-004).
- Q: What happens to the passage audio when no render cache is given? → A: It is rendered every time and only the
  returned audio holds it; the kept bytes are reported as 0 (FR-007).
- Q: Does the passage include the lead-in or release tail beyond the last bar? → A: No; the passage is exactly the frames
  from the first bar's first beat to the end of the last bar (clamped to the side's render end); loop lead-ins are the
  MG-501 loop's business (FR-001).
- Q: Where does the musician start the audition? → A: Through the A/B player's audition step (the core operation used by
  the player); the existing A/B transport plays the returned audio. No new window is added by this item.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Audition only the selected passage of one side (Priority: P1)

A musician comparing the original (A) and a candidate (B) selects a few bars, for example bars 3-4, and auditions only
that passage of one side. The passage is rendered on this computer with the built-in synthesizer; nothing leaves the
computer. The musician sees what was auditioned (side, bars, seconds) and how much memory it took: the bytes of the
passage audio, the peak and the steady memory of the program, and how much rendered audio is kept for a repeat.

**Why this priority**: it is the whole acceptance item: a selected passage is auditioned and its memory is reported.

**Independent Test**: prepare an A/B pair of a short song, audition bars 3-4 of side B, and check that the audio covers
exactly those bars, equals the same stretch of a whole render sample for sample, and that the report names peak and
steady memory and the passage bytes.

**Acceptance Scenarios**:

1. **Given** an A/B pair and a render memory limit of 256 MB, **When** the musician auditions bars 3-4 of side B,
   **Then** the audio holds exactly the frames of bars 3-4 of B (through B's own tempo map), equal sample for sample to
   those frames of a whole render of B, and the report gives the side, the bars, the start and end seconds, the passage
   bytes, the peak memory, the steady memory and the bytes kept for repeats.
2. **Given** the same pair, **When** the musician auditions the same passage again, **Then** the kept audio is reused
   (no second render) and the report says so.
3. **Given** a render memory limit smaller than the passage audio, **When** the musician auditions it, **Then** nothing
   is rendered, the refusal names the passage size and the limit and suggests a shorter passage.
4. **Given** a planted A/B player that skips the passage audition step, **When** its result is checked against the
   acceptance, **Then** the check fails because no passage was auditioned and no peak or steady memory was reported.

---

### Edge Cases

- Bars out of range (first bar below 1, last bar before the first, or a first bar at or after the end of the side's
  last note): refused with a clear message; nothing rendered.
- A last bar past the end of the song: the passage stops at the end of the side's render (its last note plus the
  release tail).
- The platform cannot report process memory: the report says the memory is not known instead of showing zero.
- A and B with different tempo maps: each side's bars are mapped through its own tempo map.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The musician MUST be able to audition a bar range (first and last bar, 1-based, inclusive) of side A or
  side B of a prepared A/B pair.
- **FR-002**: Only the selected passage MUST be rendered, on this computer, with the built-in synthesizer; the render
  MUST make no network connection and MUST NOT write the song or the candidate.
- **FR-003**: The passage audio MUST equal, sample for sample, the same frames of a whole render of that side.
- **FR-004**: Before rendering, the passage audio size MUST be compared with the render memory limit (the MG-548 setting
  for rendered audio, default 256 MB); a passage above the limit MUST be refused with code `ab.audition.budget` and a
  message naming both sizes, and nothing is rendered.
- **FR-005**: Invalid bars MUST be refused with code `ab.audition.bars`, nothing rendered.
- **FR-006**: The result MUST report the side, the bars, the start and end seconds, the frame count, the passage bytes,
  the program's peak memory and steady memory (or that they are not known), and the bytes of rendered audio kept for
  repeats.
- **FR-007**: When a render cache is given, the passage MUST be kept in it under its own audition key (side, material,
  passage), reused on a repeat of exactly that passage, and never reused for any other passage or side.
- **FR-008**: The result MUST include one plain-language sentence with the same facts.

### Key Entities

- **Passage audition request**: side (A or B), first bar, last bar, render memory limit.
- **Passage audition report**: side, bars, start/end seconds, frames, passage bytes, peak memory, steady memory, memory
  known or not, kept bytes, reused or rendered, the audio itself and the sentence.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a selected passage, 100% of the auditioned audio lies inside the selected bars and matches the whole
  render's same frames exactly.
- **SC-002**: Every audition result names the passage bytes, the peak memory and the steady memory (or says they are
  unknown); 0 results omit them.
- **SC-003**: A passage above the memory limit is refused before any audio is produced, in 100% of cases.
- **SC-004**: The planted A/B player that skips the step fails the acceptance check.
- **SC-005**: The capability works with no network and keeps the core free of the GUI toolkit (constitution Qt-free
  core rule).

## Assumptions

- "Section" in the acceptance means the passage the musician selects as a bar range (a song section is one such range).
- Peak and steady memory are the program's own process figures from the platform seam: steady = memory in use right
  after the passage is rendered and held; peak = the highest memory the program has used so far. The passage bytes are
  exact.
- The memory limit is the MG-548 rendered-audio limit; the person can change it in the memory options.
- Playback of the buffer and the GUI button are the existing A/B transport's; this feature provides the audition step
  and its report (the backlog's carried rows, if any, are not part of this item).
