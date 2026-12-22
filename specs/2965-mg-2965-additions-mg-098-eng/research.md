# Research: MG-2965

## R1. Fingerprint bytes
- Decision: each float sample's 4 bytes in little-endian order (via std::bit_cast to uint32 and shifts), hashed with the
  core sha256Hex over the whole buffer.
- Rationale: identical bytes on Windows, Linux and macOS arm64; no dependence on struct layout.
- Alternatives: hashing a 16-bit WAV of the render: rejected, quantising can hide a one-sample difference.

## R2. Fresh synthesizer in the stand-in
- Decision: the test wraps the shared stand-in table: its own newSynth resets the stand-in's frame counter, then calls the
  shared one. The shared fluid_mock.h is not changed (other tests rely on it).
- Rationale: a real FluidSynth synthesizer starts at frame 0; the shared stand-in does not, which is the planted differing case.

## R3. Proof table for AC-1 and the name items
| item | proving test (slot) |
|---|---|
| user-installed library, loaded at run time, never bundled | test_fluidsynth_loader (loadsSubstituteLibrary, loadRefusals) |
| SHA-256 per-user approval | test_fluidsynth_backend (approvalMatchesFingerprintOnly); test_fluidsynth_loader (approvedSoundFontSelectsSampledBackend, revokeApprovalOnContentChange) |
| single-threaded renders (synth.cpu-cores 1, reverb and chorus off) | test_fluidsynth_backend (rendersThroughTheTable) |
| reproducible renders | test_render_evidence (freshSynthIsReproducible) |
| absolute-path library loading | test_fluidsynth_loader (loadRefusals: a relative name is refused) |
| oscillator fallback with a reason | test_fluidsynth_loader (everyFallbackCauseHasItsOwnReason, explicitFluidSynthFallsBackVisibly) |
| approval without licence refused | test_fluidsynth_loader (approvedSoundFontSelectsSampledBackend: recordSoundFontApproval with an empty licence); test_render_evidence (manifestRefusesApprovalWithoutLicence) |
