# Research: MG-526 Audio integration gate

## Decision 1: Renderer evidence is the offline render's own buffer
- **Decision**: Record frame count, sample rate, channels, peak, RMS and SHA-256 of the 16-bit samples of the actual offline oscillator render; check determinism by rendering twice.
- **Rationale**: This is real output of the product renderer and reproducible on any host. A speaker test needs a person and a device.
- **Alternatives**: Capture from an audio loopback device (needs hardware, not reproducible; owner-pending); FluidSynth render (only if a SoundFont is configured; recorded as not run otherwise).

## Decision 2: Device loss through the shipped mock drivers
- **Decision**: Use `MockMidiOutputPort::unplug` and `MockMidiInputPort::unplug` (MG-521/MG-523) inside a real studio window.
- **Rationale**: The services' loss handling is the code under test; the mocks reproduce the driver behaviour documented in S600..S604. Labelled MOCK.
- **Alternatives**: Real unplug (owner-pending). Audio output device loss: Qt's audio sink reports a stopped state with an error when its device goes away (S480); on the offscreen test host there is no device, so playback is LOGICAL and audio-device loss is owner-pending.

## Decision 3: Duration oracle from the tempo map
- **Decision**: Hand-computed seconds for a 120 -> 90 BPM fixture; the rendered length minus the tempo-map end must equal the renderer's tail computed from its options.
- **Rationale**: Exact, independent of the renderer's code path.

## Decision 4: A/B uses the transport's own owners and the MG-518 cache
- **Decision**: Song = owner Song, candidate = owner CandidateAudition, both through `claimAndLoad`; counts from `renderCount`/`cacheHits`.
- **Rationale**: The same path the studio's comparison panels use; no new A/B UI.

## Sources
- S480 Qt 6 QAudioSink documentation (state and error reporting), registered by MG-512 - informs the audio-device-loss limitation.
- Reused: S600..S604 (WinMM MIDI input/output), S085 (SMF), MG-512..MG-525 research notes.
