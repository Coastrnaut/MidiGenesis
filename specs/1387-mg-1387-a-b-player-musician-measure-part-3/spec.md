# Feature Specification: Hear two versions at the same loudness

**Feature Branch**: `feat/b1000-io-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1387 (CAP-0097): with loudness matching on, the A/B preview applies a gain to one side so both rendered sides
measure within 0.5 LU by the BS.1770-5 integrated loudness already used by `studio listen`; the applied gain is shown, and turning
matching off restores equal 0 dB gains.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Which side gets the gain? â†’ A: The louder side is turned down. Turning the quieter one up could clip, and the product's player already never boosts.
- Q: Is the loudness measured before or after the sound is written as 16-bit audio? â†’ A: On the 16-bit samples that are written, because those are what is heard
  and what anyone can measure again.
- Q: What happens when a side cannot be measured? â†’ A: Matching is refused and nothing is written (FR-006); without matching the pair is rendered.
- Q: Is the gain written into the audio file or only shown for a player to apply? â†’ A: Into the file, so that any player gives a fair comparison. Turning matching
  off and rendering again gives the files without any gain.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Compare two versions fairly (Priority: P1)

A musician renders two versions of a song for an A/B comparison. The louder one often seems better only because it is louder. With
matching on, both are equally loud, and the musician sees by how much one side was turned down.

**Why this priority**: without it a comparison measures loudness instead of music.

**Independent Test**: render a song and a much quieter copy with matching on, and measure both files.

**Acceptance Scenarios**:

1. **Given** two versions with different loudness, **When** they are rendered as a pair with matching on, **Then** the two files measure
   within 0.5 LU of each other in integrated loudness (BS.1770-5).
2. **Given** the same pair, **When** it is rendered, **Then** the output shows for each side the loudness before and after and the gain
   applied, and only the louder side has a gain other than 0 dB.
3. **Given** the same pair, **When** it is rendered again with matching off, **Then** both gains are shown as 0.00 dB and each file is the
   same, byte for byte, as a plain render of that version.

### Edge Cases

- Both versions are equally loud: both gains are 0.00 dB.
- One side is silent or too short to measure: matching is refused with a message naming the side; nothing is written. Without
  matching the pair is still rendered.
- One version holds short loud hits and the other long quiet notes, so a match of the average level would differ from a match of the
  integrated loudness: the integrated loudness decides.
- The quieter side is never turned up, so matching cannot cause clipping.
- The target cannot be met (very quiet material, where rounding matters): the pair is refused, not reported as matched.
- An output path equals the other output path or an input: refused before anything is rendered.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One command MUST render two versions into two audio files for an A/B comparison, with matching off by default.
- **FR-002**: With matching on, a gain MUST be applied to the louder side only, so that the two written files measure within 0.5 LU in BS.1770-5
  integrated loudness, using the measurement the product already has.
- **FR-003**: The difference MUST be measured again after the gain was applied; a pair outside 0.5 LU MUST be refused.
- **FR-004**: The output MUST show each side's integrated loudness before and after, and its applied gain in dB.
- **FR-005**: With matching off, both gains MUST be 0 dB and each file MUST be byte-identical to a plain render.
- **FR-006**: When a side has no measurable loudness, matching MUST be refused with the side named and nothing written.
- **FR-007**: Neither version's project or notes may change, and a plain render MUST stay byte-identical.
- **FR-008**: Either both files are written or none is left behind.

### Key Entities

- **Preview pair**: two rendered sides, A and B, each with its loudness and gain.
- **Match result**: the gain per side, the loudness before and after, and the remaining difference.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every matched pair, the two written files differ by at most 0.5 LU when measured again.
- **SC-002**: With matching off, 100% of the written files equal a plain render, and both shown gains are 0.00 dB.
- **SC-003**: For a pair on which average level and integrated loudness disagree by more than 2 dB, the applied gain follows the integrated
  loudness.

## Assumptions

- Scope is the rendered preview: the measurement, the matching and the command. The studio's A/B player panel is being changed by another
  work item at the same time; showing the gain there is handed to that work and stays open here.
- The sound is the built-in preview synth, as for `render` today.
- The file format (16-bit stereo, 44.1 kHz) is the one of `render`.
