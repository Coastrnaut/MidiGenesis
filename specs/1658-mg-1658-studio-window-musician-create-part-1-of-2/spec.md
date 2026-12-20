# Feature Specification: Audio level per bar beside the MIDI energy proxies

**Feature Branch**: `feat/g-studio-window`
**Created**: 2026-12-20
**Status**: Draft
**Input**: MG-1658 (CAP-0237 AC-1): "Define only audio energy: RMS level per bar in dB from the offline FluidSynth
render, with SoundFont and render settings shown. Research defines no audio tension; that curve is dropped. The audio
curve is labelled 'audio level of this render, not listener energy' and drawn beside, never replacing, the MIDI proxies."

## Clarifications

### Session 2026-12-20

- Q: Does the render honour mute and solo? → A: No: the audio level describes the whole song, so the render plays every
  track (mute and solo ignored); the settings line says "all tracks".
- Q: Does the render run in the background? → A: It runs when the musician presses the button and the view says
  "Rendering..." until done; the song cannot change during it because the render works on a copy taken at the press.
- Q: Which bars are listed? → A: Bars 1 to the last bar that holds a note, or the end of the last section if later.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See how loud each bar of this render is (Priority: P1)

Beside the Energy curve (the MIDI proxies: onsets per quarter times velocity), the musician presses "Measure audio
level". The studio renders the song offline with its FluidSynth backend and approved SoundFont and shows, for every bar,
the RMS level in dBFS, captioned "audio level of this render, not listener energy", together with the SoundFont (name
and short hash) and the render settings (backend, sample rate, master gain, limiter, tail).

**Why this priority**: the acceptance criterion; it is the only audio measure research defined.

**Independent Test**: a fixture song whose bars are rendered at known amplitudes by a stand-in SoundFont backend; the
shown per-bar levels equal 20*log10(RMS) of each bar's samples; the caption and settings are shown; the Energy curve
panel is still present and unchanged.

**Acceptance Scenarios**:

1. **Given** a song and a FluidSynth backend with an approved SoundFont, **When** the musician presses "Measure audio
   level", **Then** one level per bar is shown in dBFS with one decimal, silent bars as "silent" at the -96 dBFS floor,
   with the caption and the SoundFont and render settings.
2. **Given** no FluidSynth backend or no approved SoundFont, **When** the musician presses the button, **Then** nothing is
   rendered and the view says "Audio level needs the FluidSynth render with an approved SoundFont: <reason>".
3. **Given** a shown measurement, **When** the song changes, **Then** the view marks it "Out of date: the song changed
   since this render; measure again." and does not render by itself.

### Edge Cases

- A render that fails shows "Audio level not measured: <reason>" and keeps no old values as current.
- Bars after the last note but inside the render tail are not listed; the list covers bar 1 to the last bar holding a
  note or the end of the last section, whichever is later.
- Tempo changes: each bar's samples are taken from its start to its end time on the song's tempo map.
- No audio tension curve exists anywhere in this view.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The audio level of bar b MUST be 20*log10 of the RMS of all channels' samples from bar b's start time to
  its end time in the offline render, floored at -96 dBFS (shown as "silent" at the floor).
- **FR-002**: The render MUST use only the studio's FluidSynth backend with an approved SoundFont; with none, nothing is
  rendered and the refusal of scenario 2 is shown.
- **FR-003**: The view MUST show the caption "audio level of this render, not listener energy", the SoundFont name and
  the first 12 characters of its SHA-256, and the render settings: backend name, sample rate, master gain, limiter on or
  off, tail seconds, and "all tracks" (mute and solo are not applied).
- **FR-004**: The view MUST be drawn beside the Energy curve panel in the same Energy curve dock; the Energy curve panel
  and its MIDI proxies stay as they are.
- **FR-005**: Rendering happens only on the explicit "Measure audio level" command; a song change marks the shown
  result out of date and never starts a render.
- **FR-006**: The view MUST NOT define or show any audio tension curve.
- **FR-007**: The per-bar values MUST also be listed as text (bar number and level) so they are readable by keyboard
  and screen reader; the button and the curve have accessible names.

### Key Entities

- **Audio level measurement**: backend name, SoundFont (name, SHA-256, licence), render settings, per-bar levels (bar,
  dBFS, silent), song fingerprint.

## Success Criteria *(mandatory)*

- **SC-001**: For a fixture rendered at known per-bar amplitudes, every shown level is within 0.05 dB of the expected
  20*log10(RMS).
- **SC-002**: Without an approved SoundFont, zero renders happen and the refusal text is shown.
- **SC-003**: `backlog.cap_0237.ac01_audio_level_per_bar` passes offscreen.

## Assumptions

- The studio's FluidSynth backend is the one the instrument preview resolves (approved SoundFont, run-time loaded
  library); the studio never downloads FluidSynth or a SoundFont.
- The render uses the default offline render settings (44.1 kHz, master gain 0.25, limiter on, 1 s tail), shown as used.
- The measure is a description of this render's loudness, not a quality score and not listener energy.
