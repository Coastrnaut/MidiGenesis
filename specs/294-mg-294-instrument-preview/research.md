# Research: MG-294 Instrument preview

## R1 Sampled backend: FluidSynth vs. an improved original synth

- Decision: FluidSynth 2.x as an optional, runtime-loaded backend; the original oscillator stays the default.
- Rationale: owner approval (2026-11-30) covers FluidSynth and a free GM SoundFont; FluidSynth is the reference
  open SoundFont 2 synthesizer with a stable C API (`new_fluid_settings`, `new_fluid_synth`, `fluid_synth_sfload`,
  `fluid_synth_program_change`, `fluid_synth_noteon/noteoff`, `fluid_synth_cc`, `fluid_synth_pitch_bend`,
  `fluid_synth_write_float`, `fluid_version_str`), as declared in the official headers of release v2.6.3.
- Alternatives: improving the oscillator (no sampled instruments, does not address "approved instrument");
  linking FluidSynth at build time (makes the build depend on an LGPL binary; rejected by the lead brief).

## R2 Loading model

- Decision: `LoadLibraryExW` with an absolute path and `LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR |
  LOAD_LIBRARY_SEARCH_DEFAULT_DIRS`, in `mg_qtsupport`; entry points resolved by `GetProcAddress` into a core
  function table.
- Rationale: dependencies (SDL3, sndfile shipped next to `libfluidsynth-3.dll`) resolve from the library's own
  directory, and the current directory and PATH are not searched (DLL planting). Keeps the core free of OS loaders.
- Alternatives: `QLibrary` (search order not controllable to the same degree); loader in the core (violates the
  computational-core boundary used by the architecture checks).

## R3 Release and license verification (performed 2026-11-30)

- FluidSynth v2.6.3 (GitHub release of FluidSynth/fluidsynth, published 2026-11-22, latest non-prerelease):
  asset `fluidsynth-v2.6.3-win10-x64-cpp11.zip`, 2732393 bytes, SHA-256
  `5522023a247de0e7d27c7678733d5abe7a591ef3b5fa400a520b8b50e0ae3791` (equals the digest published by GitHub).
  License: LGPL-2.1-or-later (header notice; `LICENSE` at tag v2.6.3, SHA-256
  `20e50fe7aae3e56378ebf0417d9de904f55a0e61e4df315333e632a4d3555d95`). The zip also carries `SDL3.dll` (zlib
  license) and `sndfile.dll` 1.2.2 (LGPL-2.1-or-later); all stay user-installed.
- SoundFont: FluidR3_GM from Debian `fluid-soundfont-gm_3.1-5.3_all.deb` (Debian 13 "trixie"), 119610208 bytes,
  SHA-256 `6f531493ac4e4d9772fd96b2488ea1790af81c196135fbdd25997da0781fc60e` (equals packages.debian.org).
  `FluidR3_GM.sf2` 148398306 bytes, SHA-256 `74594e8f4250680adf590507a306655a299935343583256f3b722c48a1bc1cb0`.
  License: MIT (upstream README "I hereby release Fluid under the MIT license"; Debian copyright file SHA-256
  `f2f5e6358fc7c1fe62aafc6c8229c4c5898e5afb0d4ce1322b15362a8cbd600e`).
- Rejected: GeneralUser GS 2.0.3 (official repository): license permits use, but states that the origin of some
  samples is uncertain; not clear enough for this gate.

## R4 Rendering determinism

- Decision: settings `synth.sample-rate`, `synth.gain`, `synth.reverb.active=0`, `synth.chorus.active=0`,
  `synth.cpu-cores=1`, `synth.polyphony=256`; render in blocks between scheduled events with
  `fluid_synth_write_float` (interleaved via offset/increment); identical schedule to the oscillator.
- Rationale: single-threaded rendering without effects gives reproducible output for a fixed library build and
  SoundFont; effects are an audible choice left for later.

## R5 Instrument identity and preview content

- Decision: identity (instrument set, channel, bank, program); bank 128 on channel index 9 (GM percussion), else 0.
  Phrase preview as clarified in spec; excerpt preview = first four bars of the track, soloed.
- Rationale: MIDI channel/program is what selects the SoundFont preset (GM, S086); equality of identity is a
  testable definition of "same instrument" that does not require listening.

## R6 Listening and speaker checks

- Decision: not automated. Render-level evidence only (hash, duration, peak/RMS, non-silence). Listening comparison
  design follows S037/S038 (MUSHRA/BS.1116 framing) when a human session is run; recorded as pending.
