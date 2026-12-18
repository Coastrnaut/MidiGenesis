# Quickstart: MG-3522

Build (agent slot, Release, through the build token) and run the feature test:

```text
ctest --preset agent-ninja-release -R "^core\.soundfont_record$" --output-on-failure
```

Expected `soundfont_record_check: OK`. It covers: a FluidSynth (mock) render via renderWav writes the record with name,
hash and licence (SC-001); an empty licence reads unknown; a bundle with the backend lists
`preview.wav.soundfont.json`; the check passes on its own sound and reports `soundfont_record.mismatch` after one byte
changes (SC-002); oscillator renders and bundles write no record and their bytes match a render without the change
(SC-003); the WAV hash is the same as the backend's direct render encoded (SC-004).

Regression: `^(core\.fluidsynth_standalone|test_fluidsynth_backend|test_fluidsynth_loader|test_export|core\.export_assistant_standalone|test_export_assistant)$`.
