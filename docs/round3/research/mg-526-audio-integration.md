# MG-526 Audio integration gate: research notes

Round 3 research note for the playback phase gate (MG-512..MG-526). One registered source (S480) informs MG-526
directly; the phase's own sources (S600..S609 for MIDI devices, guided export and playback accessibility, S540..S543
for meters, cache and streaming) informed the features the gate exercises.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S480 | The Qt Company, QAudioSink Class (Qt Multimedia 6) | Detailed Description (state and error), stop(), start() | The audio sink reports its state through a signal; on an error it enters the stopped state and `error()` names the cause; an underrun sends silence and goes idle. | Audio-output device loss is reported by the sink as a stopped state with an error, which a test host without a device cannot produce; so the gate labels playback LOGICAL and keeps audio-device loss owner-pending, while MIDI device loss is exercised with the shipped mock drivers. | Faking a sink error (rejected: would be a mock presented as a device result). | `test_audio_integration` (labels), evidence README |

Decisions without an external source:

- The renderer evidence is the actual offline render: frame count, peak and a SHA-256 of the 16-bit samples, and the exported WAV and streamed frames must equal it.
- The duration oracle is the hand-computed tempo map (120 BPM for bars 1-8, 90 BPM for bars 9-16: 37.333 s) plus the renderer's own tail.
- Every printed result carries ACTUAL, LOGICAL or MOCK; speaker listening, DAW import, hardware MIDI unplug and audio-device loss are listed as OWNER-PENDING.

Limitations:

- Automated gate; no listening, no DAW and no hardware device was used. A FluidSynth SoundFont render runs only where a SoundFont is configured; otherwise the oscillator synth is the renderer under test.
