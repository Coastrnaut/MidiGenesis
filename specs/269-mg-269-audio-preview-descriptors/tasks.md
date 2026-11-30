# Tasks: MG-269 Audio preview descriptors

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare `PcmClip`, `audioPreviewOptions()`, `pcmFromBuffer()`, `previewPcm()`, `decodePcm16Wav()`, `computeAudioDescriptors(clip)` and `computeAudioPreviewDescriptors(c)` in include/midigenesis/analysis/metric_registry.h (FR-001, FR-004)

## Phase 2: Foundational

- [X] T002 Declare `audioSpecs()` and `computeAudioMetrics(c)` in src/analysis/metric_families.h; append the family to `buildRegistry()` and `computeExtendedMetrics()` in src/analysis/metric_registry.cpp (FR-001, FR-002)

## Phase 3: User Story 1 - Analytic PCM descriptors (P1)

**Independent test**: sine RMS -9.031 / peak -6.021 / crest 3.010 dB / centroid within 2% of 1000 Hz; half silence 0.5 +/- one window; full-scale square clipping 1 and crest 0; clicks every 0.25 s -> 4 per second.

- [X] T003 [US1] Write failing tests `registered`, `analyticSine`, `halfSilence`, `fullScaleSquare`, `clickTrain`, `wavRoundTrip` in tests/unit/test_metric_audio.cpp (FR-001, FR-002, FR-004, FR-009, SC-001)
- [X] T004 [P] [US1] Add `audio-describe <wav>` and `audio-render <fixture> <wav>` to tests/tools/metric_tool.cpp (FR-007)
- [X] T005 [P] [US1] Add the audio section to tests/oracles/metric_family_oracle.py: Python writes analytic 16-bit WAVs (sine, half silence, square, clicks, mono, short clip), recomputes all seven from the int16 samples with its own windowing and FFT, compares with `metric_tool audio-describe` (rel tol 1e-9) and with closed forms; for each reference fixture reads `audio-render` output and compares with the dump values (FR-007)
- [X] T006 [US1] Record the failing build to .autonomy/evidence/MG-269/red-phase-build.log
- [X] T007 [US1] Implement src/analysis/metric_audio.cpp: specs (family `audio`, category arrangement, descriptor), clip validation ("channels not 1/2, rate out of range" -> all unknown), mono fold-down, RMS/peak/clipping ("abs(int16) >= 32767")/crest, 10 ms windows (floor(rate/100)), silence (< -60 dBFS), transients (>= -40 dBFS, >= 2x previous, >= 5 windows apart), centroid (1024 periodic Hann, k = 0..512, blocks >= -60 dBFS), radix-2 FFT, WAV decoding, preview render + quantization identical to encodeWav16

## Phase 4: User Story 2 - Timbre vs composition (P1)

**Independent test**: same notes on program 0 (triangle) vs program 80 (saw): centroid differs (saw higher), every non-audio value identical; 4 vs 8 onsets on one program: transient density higher, symbolic metrics differ.

- [X] T008 [US2] Write tests `timbreNotComposition`, `compositionChangesTransients`, `explanationNamesInstrumentSet` in tests/unit/test_metric_audio.cpp (FR-006, SC-002)

## Phase 5: User Story 3 - Unknowns and error paths (P2)

- [X] T009 [US3] Write tests `silentAndEmpty` (empty composition: silence 1, peak/clipping known, RMS/crest/transients/centroid unknown), `renderFailure` (preview length bound exceeded -> all unknown with the error code), `invalidClip` (0 frames, 3 channels, rate 1000 -> all unknown), `shortClip` (< 1024 frames -> centroid unknown), `badWav` (decoder rejects non-PCM16) in tests/unit/test_metric_audio.cpp (FR-005, SC-004)

## Phase 6: Polish

- [X] T010 Regenerate docs/metrics/metric-catalog.md and metric-registry.json with `metric_tool write-docs docs/metrics`; add the audio section (formulas, timbre vs composition, what audio cannot say, non-redundancy) to docs/metrics/round2-families.md (FR-006)
- [X] T011 Run native gates (Debug, Release, core-only) incl. core.metric_baseline, benchmark.round1_baseline, oracle.metric_families; save logs with exit codes and test counts under .autonomy/evidence/MG-269/ (FR-007, FR-008, SC-003)
- [X] T012 Commit `feat(mg-269): ...` without attribution trailers

## Dependencies

T001-T002 -> US1 -> US2 -> US3 -> polish; test tasks T003/T008/T009 are written before T006 (red build).

## Parallel opportunities

T004 and T005 alongside T003 (different files).

## Implementation strategy

MVP = US1 analytic PCM descriptors; then the timbre/composition evidence; then error paths and docs.

## Phase 7: Convergence

- [X] T013 Add test `muteAndSolo` (a muted track and a non-soloed track add nothing to the preview: descriptors equal those of the composition without them) in tests/unit/test_metric_audio.cpp per Spec Edge Cases (partial)
- [X] T014 Add test `stereoChannels` (left at full scale, right silent: clipping ratio 0.5 and peak at full scale over all channel samples, mono RMS 6.02 dB below the left channel) in tests/unit/test_metric_audio.cpp per Spec Edge Cases (partial)
