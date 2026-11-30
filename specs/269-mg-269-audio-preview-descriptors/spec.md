# Feature Specification: MG-269 Audio preview descriptors

**Feature Branch**: `worktree-agent-ae7e36af59a69472a` (spec directory `269-mg-269-audio-preview-descriptors`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-269 Audio preview descriptors: Add RMS, crest factor, silence fraction, transient density, peak/clipping and spectral centroid using same instrument renders. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Analytic PCM fixtures; distinguish timbre from composition. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (offline, Qt-free, the renderer and instrument set already exist in the core, no new dependency, no external audio).

- Q: Which signal exactly is described: the floating-point render or the exported 16-bit preview? → A: The 16-bit PCM preview, quantized exactly like the existing WAV export (clamp to -1..1, round(x * 32767)). Samples are read as value / 32768; the mono fold-down is the mean of the channels. Describing the exported integers lets an independent checker recompute every value from a WAV file bit-exactly.
- Q: How are level, peak, clipping and crest factor defined? → A: RMS = 20 log10(sqrt(mean of mono^2)) dBFS; peak = 20 log10(max |sample| over every channel sample) dBFS (digital zero reported as the -120 dBFS floor); clipping ratio = samples (all channels) with |value| >= 32767 / all samples; crest factor = 20 log10(max |mono| / RMS of mono) dB.
- Q: How are silence and transients detected? → A: The mono fold-down is cut into consecutive 10 ms windows (floor(rate / 100) frames; a shorter final window counts). A window is silent when its RMS < -60 dBFS. A transient is a window whose RMS is >= -40 dBFS and >= 2x (+6 dB) the previous window's RMS (0 before the first), at least 5 windows (50 ms) after the previous transient; density = transients / duration in seconds.
- Q: How is the spectral centroid computed? → A: Consecutive non-overlapping 1024-frame blocks of the mono fold-down (a shorter final block is ignored), each multiplied by a periodic Hann window w[n] = 0.5 - 0.5 cos(2 pi n / 1024); magnitude spectrum |X_k| for k = 0..512, f_k = k * rate / 1024; block centroid = sum f_k |X_k| / sum |X_k|, for blocks whose unwindowed RMS is >= -60 dBFS; the descriptor is the plain mean over those blocks (Hz).
- Q: What are the preview settings, normalizations, confidence and unknown rules? → A: Preview = 22050 Hz, 1 s tail, default gain and limiter, mute/solo respected, at most 600 s, instrument set `midigenesis-osc-v1`. Normalized: RMS and peak (dB + 60) / 60; crest dB / 20; silence fraction as is; transient density / 10 per second; clipping min(1, 100 x ratio); centroid / Nyquist. Confidence = min(1, seconds / 10) (spectral: blocks / 20). Unknown: render failure, zero frames, bad channel count (not 1 or 2) or rate (not 8000..192000) -> all seven; silent (no window at or above -60 dBFS) -> RMS, crest, transient density and centroid unknown while silence fraction, peak and clipping stay known; no non-silent spectral block -> centroid unknown.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Measured descriptors of a preview render (Priority: P1)

A producer previews a composition through the project's own offline instrument set and wants plain signal
measurements of that preview: overall level (RMS), peak level, how many samples hit full scale (clipping),
how peaky the signal is relative to its level (crest factor), how much of the preview is silent, how many
energy onsets occur per second (transient density) and where the spectral "centre of mass" lies (spectral
centroid).

**Why this priority**: Every symbolic metric so far describes notes. A render can still be silent, clipped or
unexpectedly dull or bright for reasons the notes do not reveal (instrument choice, mixing, limiter). These
descriptors make such properties visible, measured on the same deterministic instrument set for every song so
comparisons are like for like.

**Independent Test**: analytic PCM signals with known closed-form answers: a full-length sine of amplitude A
has RMS A/sqrt(2), peak A, crest factor sqrt(2) (3.01 dB), silence fraction 0 and a spectral centroid near its
frequency; digital silence is silent everywhere; a square wave at full scale clips every sample; a click
train at a known rate has that many transients per second.

**Acceptance Scenarios**:

1. **Given** a 1 kHz sine of amplitude 0.5 for 1 s, **When** described, **Then** RMS = -9.03 dBFS (+/- 0.01), peak = -6.02 dBFS (+/- 0.01), crest = 3.01 dB (+/- 0.01), silence fraction 0, clipping 0, centroid within 2% of 1000 Hz.
2. **Given** a signal that is half sine, half digital silence, **Then** silence fraction = 0.5 (+/- one analysis window) and RMS is 3.01 dB lower than the full sine.
3. **Given** a full-scale square wave, **Then** every sample counts as clipped (clipping ratio 1) and crest factor is 0 dB.
4. **Given** isolated clicks every 250 ms over 2 s of silence, **Then** transient density = 4 per second.

---

### User Story 2 - Distinguish timbre from composition (Priority: P1)

A reviewer must not mistake an instrument change for a compositional change, or the reverse. The same notes
rendered with a bright instrument and with a dull instrument must change the timbral descriptors (spectral
centroid) while every symbolic (note-based) metric stays identical; changing the notes while keeping the
instrument changes symbolic metrics and the onset-driven audio descriptors.

**Why this priority**: The acceptance of the feature explicitly requires this separation; without it audio
descriptors could be misread as statements about the composition.

**Independent Test**: one melody rendered with a triangle-wave program and a sawtooth program; one melody
with twice as many onsets on the same program.

**Acceptance Scenarios**:

1. **Given** identical notes on a triangle-wave program and a sawtooth program, **When** both previews are described, **Then** the sawtooth centroid is higher, and all non-audio registry metric values are identical between the two.
2. **Given** the same program with a melody of 4 onsets vs 8 onsets in the same span, **Then** transient density of the second is higher and the symbolic onset metrics differ.
3. **Given** any audio descriptor, **Then** its explanation names the instrument set used and states that it describes the render (timbre, mix and limiter), not the composition.

---

### User Story 3 - Explicit unknowns and error paths (Priority: P2)

A user receives unknown (never a misleading 0) when the preview cannot be described.

**Acceptance Scenarios**:

1. **Given** an empty composition (render is only the silent release tail), **Then** silence fraction = 1, peak and clipping are reported, and RMS, crest factor, transient density and spectral centroid are unknown ("silent render").
2. **Given** a composition whose preview would exceed the preview length bound, **Then** all seven are unknown with the render error in the explanation.
3. **Given** PCM with zero frames, an unsupported channel count or an invalid sample rate, **Then** all seven are unknown with the reason.

### Edge Cases

- Stereo previews are folded to mono (mean of channels) for level, silence, onset and spectral measurements; peak and clipping look at every channel sample.
- Clipping means a 16-bit sample at full scale (|value| >= 32767); the default preview limiter normally prevents it, so clipping is expected to be 0 for previews and is exercised by analytic fixtures.
- A preview shorter than one spectral frame has an unknown centroid.
- Muted or non-soloed tracks are silent in the preview, exactly as in the existing renderer.
- The naive oscillators alias; the centroid includes aliased energy because it describes the actual render.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Add seven descriptors of a 16-bit preview render: RMS level, peak level, clipping ratio, crest factor, silence fraction, transient density and spectral centroid, appended to the registry after the expressive family as family `audio`.
- **FR-002**: Each is registered with all registry fields as a neutral descriptor (never a quality or perception claim); values carry raw value, units, normalized value, confidence, unknown flag and explanation.
- **FR-003**: Descriptors are computed offline from the project's own deterministic renderer and instrument set only, with fixed preview settings; no downloads, no third-party audio models or samples, no network.
- **FR-004**: The same descriptors are computable directly from PCM (in-memory or a 16-bit PCM WAV file) so analytic fixtures can be checked.
- **FR-005**: Unknown rules per User Story 3; silence is reported as data (silence fraction 1), not as a zero level.
- **FR-006**: Timbre/composition separation is demonstrated by fixtures (User Story 2) and documented, including what a rendered-audio descriptor cannot say (perceived loudness, quality, mix intent, real instruments).
- **FR-007**: An independent oracle recomputes all seven from the same PCM samples (analytic fixtures and reference fixture previews) with 0 mismatches.
- **FR-009**: Exact semantics, preview settings, normalizations, confidence and unknown rules per Clarifications (16-bit preview, 10 ms windows, -60 dBFS silence, +6 dB / -40 dBFS / 50 ms transients, 1024-point Hann centroid).
- **FR-008**: The 39 frozen baseline metric values, the round-1 catalog, the baseline computation and the composite score stay byte-identical; existing families are unchanged.

### Key Entities

- **Preview render**: 16-bit PCM produced by the project renderer with fixed preview settings and a named instrument set.
- **Analysis window**: 10 ms block of the mono fold-down used for silence and onset detection.
- **Spectral frame**: fixed-length Hann-windowed block of the mono fold-down used for the centroid.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All analytic PCM fixtures reproduce their closed-form values within the tolerances in User Story 1.
- **SC-002**: The timbre fixture changes the centroid while 100% of non-audio registry values stay identical.
- **SC-003**: Oracle 0 mismatches; baseline 0 differences; registry 103 -> 110 metrics.
- **SC-004**: Every unknown case in User Story 3 reports unknown with an explanation.

## Assumptions

- Preview settings: 22050 Hz stereo, 1 s release tail, the renderer's default gain and soft limiter, mute/solo respected, at most 600 s; instrument set `midigenesis-osc-v1`.
- Levels are digital full-scale measures (dBFS), not perceived loudness (no K-weighting or gating); the centroid is a physical spectral statistic, not perceived brightness.
- Non-goals: no loudness normalisation or mastering, no perceptual or quality model, no audio input from users' recordings beyond PCM WAV for fixtures, no comparison against external audio.
- Read-only analysis; locks unaffected; Qt-free core; no new dependency.
