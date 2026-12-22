# Feature Specification: MG-2313 per-track silent and clipped naming, labelled loudness-matched A/B

**Feature**: `2313-mg-2313-extends-mg-092-audio-evaluation` · **Created**: 2026-12-22 · **Status**: Draft
**Input**: ledger AC-1 of MG-2313 (rule-8 residual of the passed MG-092, source R8-040): per-track silent naming;
loudness-matched labelled A/B mode.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The render report names silent and clipped tracks (Priority: P1)

As a person checking a render, I want each track listed with its level, and every silent or clipped track named, so a
part that made no sound or distorted is found without listening (backlog.r8_040.ac01).

**Independent Test**: a synthetic song with one normal track, one track with no notes, one track with only very quiet
notes, one track loud enough to clip without the limiter, and one muted track; the report lists all five with the right
status and names the silent and clipped ones.

**Acceptance Scenarios**:

1. **Given** the song above rendered without the limiter, **When** the report is made, **Then** the empty and the very
   quiet tracks are "silent", the loud one "clipped", the muted one "muted", the normal one "ok", and the summary line
   names the silent and clipped tracks.
2. **Given** the same song with the limiter on, **When** the report is made, **Then** no track is "clipped".
3. **Given** the same song, **When** the whole song is rendered and described, **Then** the render and its descriptors
   equal those before this feature.

### User Story 2 - Two renders compared at equal loudness, with their labels shown (Priority: P1)

As a person comparing two versions, I want the louder one turned down to the quieter one's loudness, with each side's
label and gain shown, so I compare the music and not the volume (backlog.r8_040.ac02).

**Independent Test**: two synthetic renders 6 dB apart; after matching, their loudness agrees within 0.1 dB, the louder
one's gain is about -6 dB, the quieter one's is 0 dB, and both labels are shown.

**Acceptance Scenarios**:

1. **Given** renders labelled "take 1" and "take 2", 6 dB apart, **When** matched, **Then** both have the quieter one's
   loudness within 0.1 dB, gains are reported per label, and no sample grows.
2. **Given** a silent render on either side, **When** matched, **Then** it is refused (ab.silent) and names the side.
3. **Given** an empty label, two equal labels, or different sample rates or channel counts, **When** matched, **Then** it
   is refused (ab.bad_label, ab.format_mismatch).
4. **Given** any result, **When** its text is shown, **Then** it says the comparison is labelled, not blind, and that
   matched loudness is no judgement of quality.

### Edge Cases

- A track whose notes are all outside the render bound counts as silent.
- Equal loudness on both sides: both gains are 0 dB.
- A muted track is not rendered and is reported as muted, never as silent.
- Solo flags are ignored for the per-track report (each track is rendered alone).

## Clarifications

### Session 2026-12-22

- Q: Which loudness measure is matched? → A: the RMS of the whole buffer in dBFS (the MG-092 descriptor); no
  perceptual weighting is claimed.
- Q: Is the louder side lowered or the quieter side raised? → A: the louder side is lowered, so no sample grows and no
  new clipping can occur.
- Q: How are the track lines ordered? → A: in the song's track order; the summary lists names in the same order.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The per-track report renders each unmuted track alone with the caller's render options and the same
  instrument set, and records its peak, loudness and clipped-sample count.
- **FR-002**: Status per track: "muted" (muted in the song), "silent" (no notes, or peak at or below -60 dBFS),
  "clipped" (one or more clipped samples), else "ok"; silent is checked before clipped.
- **FR-003**: The report has one line per track, "<name>: <status> (peak <p> dBFS, RMS <r> dBFS[, <n> clipped samples])",
  a muted track's line is "<name>: muted" with no measurements (it is not rendered), and a summary
  "silent: <names|none>; clipped: <names|none>".
- **FR-004**: The A/B match takes two renders with labels; the louder one is scaled down to the quieter one's RMS, the
  quieter one is unchanged; gains in dB, RMS before and after are reported per label.
- **FR-005**: The match refuses silent input (ab.silent, at or below -60 dBFS RMS), empty or equal labels (ab.bad_label)
  and different sample rates or channel counts (ab.format_mismatch).
- **FR-006**: The match text states "labelled comparison, not blind; equal loudness is not a quality judgement".
- **FR-007**: Existing render and describe results are unchanged; no metric is added or changed.

### Key Entities

- **Track render line**: track id, name, status, peak dBFS, RMS dBFS, clipped samples.
- **Labelled A/B**: two sides (label, gain dB, RMS before, RMS after, buffer) and the matched RMS.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: backlog.r8_040.ac01 and ac02 pass in the targeted run and the batch gate; the MG-092 audio tests still pass.
- **SC-002**: 0 existing goldens change.
- **SC-003**: Planted faults caught: a report that never says silent (ac01) and a match that does not lower the louder
  side (ac02).

## Assumptions

- Surfacing in a CLI command, the studio's render report and an A/B player is a later split (interface, references and
  GUI catalogue work); this feature delivers the measured core both will call.
- Synthetic fixtures only; no listening claim is made.
