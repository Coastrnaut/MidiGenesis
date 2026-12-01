# Contract: MG-526 gate tests

## core.audio_integration (Qt-free)
- Executable `audio_integration_check`, links mg_core only. Prints `audio_integration_check: OK` on success; any failed check prints `FAIL:` with the step and exits non-zero.
- Output lines: `[ACTUAL] render song frames=<n> sr=<sr> ch=<c> peak=<p> rms=<r> sha256=<hex>` and the same for the candidate, the stream comparison and the export WAV.

## test_audio_integration (QtTest, RUN_SERIAL)
- Slots: fullSongPlayback, regionAudition, abSwitching, metersFollowAudio, previewAndKeyAudition, guidedExport, midiOutputLoss, midiInputLoss, ownerPendingListed.
- Each slot prints labelled lines; no slot opens an audio device, a MIDI device or the network.

## Labels
- ACTUAL: produced by the product renderer or exporter on this host.
- LOGICAL: transport played without an output device.
- MOCK: mock MIDI drivers.
- OWNER-PENDING: listed, never executed by the tests.
