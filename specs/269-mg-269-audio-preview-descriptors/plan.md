# Implementation Plan: MG-269 Audio preview descriptors

**Branch**: `worktree-agent-ae7e36af59a69472a` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add the `audio` family (7 descriptors) in Qt-free `src/analysis/metric_audio.cpp`, appended after
`expressive`. The composition path renders a fixed preview with the existing original oscillator renderer
(`mg::audio::render`, instrument set `midigenesis-osc-v1`, 22050 Hz, 1 s tail, limiter on, at most 600 s),
quantizes it exactly like `encodeWav16`, and describes the 16-bit samples: RMS, peak, clipping ratio, crest
factor, silence fraction (10 ms windows below -60 dBFS), transient density (+6 dB / -40 dBFS / 50 ms
refractory energy rises) and spectral centroid (1024-point periodic Hann, non-overlapping, own radix-2 FFT).
The same descriptors are computable from any PCM clip or 16-bit PCM WAV bytes, which is how the analytic
fixtures and the independent oracle check them. Timbre vs composition is demonstrated by rendering the same
notes with two programs (centroid changes, every symbolic metric identical).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Python 3 stdlib oracle (`wave`, `struct`, `math`)

**Primary Dependencies**: mg_core only (`midigenesis/export/audio.h` renderer, already in core; no new library)

**Storage**: none (oracle writes temporary WAV files in a temp directory it deletes)

**Testing**: QtTest `test_metric_audio`; `oracle.metric_families` (analytic WAVs + reference fixture previews); `core.metric_baseline`; `benchmark.round1_baseline`; `test_metric_pitch` (registry size = computeAllMetrics size)

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: preview render + description of the reference song (~4 min) under 10 s in Debug; FFT O(N log N)

**Constraints**: baseline byte-identical; deterministic (renderer is deterministic, noise from a fixed LCG seed per note); no Qt; no network; no samples or third-party audio code

**Scale/Scope**: 7 metrics; registry 103 -> 110

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: renders with the core's original oscillator engine; no download, no model |
| III Modular engines | Pass: new family file; analysis -> export include stays inside the core layer (dependency rules allow it) |
| IV MIDI correctness | Not affected (read only) |
| V Test-first | Pass: red build to `.autonomy/evidence/MG-269/red-phase-build.log`; oracle extension |
| VI Honest quality | Pass: descriptors of a render, not perceived loudness, brightness or quality; explanations name the instrument set |
| VII Provenance | Pass: Peeters et al. 2011 (Timbre Toolbox), Bello et al. 2005 (onset detection), Harris 1978 (Hann window), ITU-R BS.1770-5 (cited for what is not measured); concepts only, no code copied |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/analysis/metric_registry.h  # + PcmClip, audioPreviewOptions, previewPcm, pcmFromBuffer,
                                                #   decodePcm16Wav, computeAudioDescriptors(clip), computeAudioPreviewDescriptors(c)
src/analysis/metric_audio.cpp                   # new: specs, PCM description, preview render, FFT
src/analysis/metric_families.h                  # + audioSpecs, computeAudioMetrics
src/analysis/metric_registry.cpp                # append family (specs + compute)
tests/unit/test_metric_audio.cpp                # new: analytic PCM, timbre vs composition, unknowns, WAV round trip
tests/tools/metric_tool.cpp                     # + `audio-describe <wav>` and `audio-render <fixture> <wav>` (additive)
tests/oracles/metric_family_oracle.py           # + audio section: analytic WAVs and fixture previews
docs/metrics/*                                  # regenerated + round2-families.md section
```

Migration: append-only; the `dump` output gains the seven audio values automatically (extended metrics);
existing values unchanged.

## Complexity Tracking

None.
