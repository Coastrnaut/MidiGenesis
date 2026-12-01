# MG-526 Audio integration gate - evidence

Worktree agent run, 2026-12-01, on branch commit 34fe5d0a (main 040057d8 with MG-521..525 merged) plus the MG-526..534
working tree. Release build (Qt 6.11.1, MSVC, /W4 /WX) and the Qt-free core preset; no Debug build (owner speed rules).

Labels: ACTUAL = product renderer or exporter output on this host; LOGICAL = transport without an output device;
MOCK = MG-521/MG-523 mock MIDI drivers; OWNER-PENDING = listed, not executed, not claimed.

Files:
- `red-phase-build.log`: the Qt-free gate was written before MG-521..525 were merged; it failed to compile (C1083, `export_assistant.h` missing).
- `core-configure.log`, `build-release.log`, `core-build-debug.log`: builds (0 warnings).
- `ctest-release-targeted.log`: 59/59 (the gate suites plus every playback, MIDI, export, timeline, studio, focus, naming and keymap suite).
- `ctest-core-debug.log`: Qt-free core preset, 303/303 (includes `core.audio_integration`).
- `ctest-governance-docs-ux.log`: 74/74 governance, docs, UX, design, research and policy checks.
- `test_audio_integration.txt`: 11/11 studio-level slots with their labelled lines.

Results:
- [ACTUAL] Song render (original oscillator synth, no SoundFont configured on this host, so no FluidSynth render was run): 1,690,501 frames at 44.1 kHz stereo, 38.333356 s = tempo-map end 37.333344 s + 1.000 s renderer tail (difference 12 microseconds, under one frame), peak -6.87 dBFS, SHA-256 `e80e8b07...`. The Qt-free check renders the same song to the same hash, twice (deterministic); unmuting the muted lead changes it.
- Tempo map: bar 9 at 16.000000 s, bar 13 at 26.666672 s, end 37.333344 s (hand-computed 26.666667 / 37.333333; 90 BPM is stored as 666,667 microseconds per quarter).
- [LOGICAL] Region audition: loop at the bar 9 and bar 13 boundaries; a seek inside keeps the loop; Next/Previous bar move exactly one bar and the status names the bar.
- [ACTUAL] A/B: 6 switches = 2 renders + 4 cache hits, 5 preemptions, A and B hashes differ; an edit makes the song audio stale (play refused with `transport.stale`), meters drop the old audio, the next play renders a new hash; the candidate is served from the cache unchanged.
- [ACTUAL] Streaming: the studio's 37 s song streamed from the worker (threshold 10 s) equals the whole render frame for frame.
- [LOGICAL] Instrument preview preempts the song; key press/release and cancel leave nothing playing; the song plays again.
- [ACTUAL] Guided export into a new folder: 12 files exactly as planned; song MIDI byte-identical to the SMF writer, 240 notes back, conductor End Of Track at the song's end tick (16 bars); song WAV samples identical to the transport's audio; stem metadata holds no export folder path.
- [MOCK] MIDI output unplugged after 118 messages: state Lost, playback stopped, 0 further send attempts, no other device opened, song unchanged, status "MIDI output: Synth A disconnected"; the in-app transport still plays.
- [MOCK] MIDI input unplugged during a take: recording stopped, 2 notes kept for review (not applied), song unchanged.

Defects the gate found and fixed:
- The studio's song path never streamed: the instrument preview hands the transport an `OscillatorBackend` object, and streaming was enabled only for a null backend (`src/qt/transport.cpp`). The oscillator object now streams like the null backend.
- Next bar then Previous bar could land one bar early in a 90 BPM section, because the playhead read back a rounding error short of the bar line (`MainWindow::stepBar`, MG-525). The bar is now read with a 0.5 ms tolerance.

OWNER-PENDING (not executed, not claimed): speaker listening of the gate song and the exported WAV; DAW import of
the guided export folder; a hardware MIDI output unplugged during playback; a hardware MIDI input unplugged during
recording; an audio output device removed during playback.

Notes: `test_studio::jobsResponsiveCancelTimeoutRetry` (a timing check, `ticks > 5`) failed once under parallel load
and passed on two reruns and in the final targeted run; it is unrelated to this feature.
