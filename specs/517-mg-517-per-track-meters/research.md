# Research: MG-517 Per-track meters

Sources are registered as S540 and S480 (docs/research/sources.json, docs/research/source-register.md) and summarised in docs/round3/research/mg-517-per-track-meters.md.

## Decision 1: Measure stems, not notes

- **Decision**: render each audible track alone with the same backend and settings and measure its samples.
- **Rationale**: the acceptance gate forbids simulated activity. Note on/off with velocity would be a model of loudness, not an observation (decay, release tails and synth timbre all change the level).
- **Alternatives**: (a) note-driven animation (rejected: simulated); (b) instrumenting the oscillator mix loop to accumulate per-track sums in one pass (rejected for now: it only works for the original oscillator, not for the run-time FluidSynth backend; the stem path works for any `SynthBackend`).

## Decision 2: Sample peak and RMS in dBFS, 50 ms windows, 10 Hz refresh

- **Decision**: per window, sample peak and RMS over all channels in dBFS (floor -120), clipped when any |sample| >= 0.999.
- **Rationale**: S540 (EBU Tech 3341 v4, 2.2) sets loudness windows of 0.4 s and 3 s and a live update rate of at least 10 Hz, and asks meters to state when they use parameters other than the standard set. These are level meters, not loudness meters, and the label says so. 50 ms windows give a distinct value for each 10 Hz refresh.
- **Alternatives**: LUFS (rejected for this feature: K-weighting and gating are a separate measurement; the master WAV report already has RMS/peak); true peak with oversampling (rejected: sample peak matches the existing MG-100 descriptor convention).

## Decision 3: Logical versus device mode

- **Decision**: meters follow the transport playhead. With no audio device (tests, headless), the mode is logical and the label says the levels are measured from rendered audio at the logical playhead, not from device output.
- **Rationale**: S480 (Qt 6 QAudioSink) separates processed audio time from elapsed time and describes an idle state when the sink runs out of data; device output timing is a different observation from the offline render, so it is never implied.
- **Alternatives**: hide meters when no device (rejected: removes a useful, honest view).

## Decision 4: Master from the played PCM

- **Decision**: the master meter measures the exact int16 PCM the player streams.
- **Rationale**: it is the audio the user hears (after the limiter and 16-bit conversion), so clipping there is the real played signal.
