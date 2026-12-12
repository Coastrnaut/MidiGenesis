# Implementation Plan: Listening packet per b5 Rev 3 (MG-1140)

**Branch**: `round8/specs-mg1140` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1140-mg-1140-listening-packet/spec.md`

## Summary

Build the b5 Revision 3 listening packet tool: a Qt-free two-stream draw that reproduces research's `draw_codes.py`
byte for byte (`selection_sha256`, `mapping_sha256`), the excerpt/fade/RMS pipeline over the single existing render
path (MG-294 FluidSynth backend, MG-284 oscillator only for a whole packet), a BS.1770-5 integrated-loudness function
with the 44.1 kHz coefficients derived from libebur128's prototype constants, the section-at-start lookup, the
`studio listen packet|unblind` commands with a provenance record for a hash-pinned round8 build, and the read-only
`mg_evidence listening-check` with a leak scan. Seven slices, each at most 3 h.

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang/Apple Clang dev platforms)

**Primary Dependencies**: mg_core (core/random.h, core/time.h, midi/smf, export/audio.h, export/fluidsynth.h,
analysis/blind_listening.h, analysis/preference_loop.h `pathInsideFolder`); mg_studio_cli (studio command family);
mg_evidence (tools/evidence); mg_qtsupport only for `qt::FluidSynthLibrary` in the `midigenesis_ws` host. No new
third-party code: libebur128 is cited for constants and formula only (MIT; no code copied).

**Storage**: files only (packet folder, key folder with `key.json`, `build.log`, `provenance.json`, `staging/`).

**Testing**: CTest; Qt-free unit tests on planted buffers and planted SMF fixtures; CLI tests through
`midigenesis_studio_core` (oscillator) and `midigenesis_ws` with MG-294's `tests/tools/fake_fluidsynth.cpp`;
pinned draw expectations from one run of research's draw_codes.py (research/paper commit and script sha256 recorded).

**Target Platform**: Windows x64 of record; Linux and macOS CI (determinism of draw, key and LUFS at 0.01).

**Project Type**: native CLI tools (studio command family, mg_evidence).

**Performance Goals**: 50 whole-song renders plus LUFS in about 10-20 min machine time (b5 §14); LUFS of one 45 s
excerpt under 1 s.

**Constraints**: offline, 0 USD, Qt-free core, no second renderer, no holdout path, never run inside the quiet window,
key always outside the listener folder; MG-284/MG-632/MG-1045 outputs byte-identical.

**Scale/Scope**: up to 20 pairs + 10 singles (50 WAVs, about 379 MiB), up to 200 pool lanes rows per lane.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: C++/CMake only; draw and key byte-identical across the three platforms (RandomStream). |
| II Offline deterministic core | Pass: loudness, excerpt, section lookup, draw and sheet parsing in mg_core / Qt-free studio CLI; seeded streams only (no std::shuffle). |
| III Safe optional integrations | Pass: FluidSynth loaded by absolute path by the ws host only; SoundFont approved by sha256 (review register row 15); no download, no fallback. |
| IV MIDI correctness | Pass: sections from the existing SMF import (MG-830); input sha256 re-checked. |
| V Test-first | Pass: b5 §13 tests 1-27 plus oracle-agreement, provenance and leak tests written first per slice. |
| VI Honest claims | Pass: no render-quality claim; counts only, no inference; LUFS logged only; tone tests marked mechanical (BS.1770-5 scope note); 15 ms fade-in marked unverified. |
| VII Provenance | Pass: S883 upgraded to full text and a new libebur128 source entry (b43 drafts); MIT preserved; WAVs never committed. |

Post-design re-check: pass (no violations; Complexity Tracking empty).

## Project Structure

### Documentation (this feature)

```text
specs/1140-mg-1140-listening-packet/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/ (studio-listen.md, listening-check.md, draw-and-digests.md)
├── checklists/
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/analysis/listening_draw.h      # new: two-stream draw, codes, digests (Qt-free)
src/analysis/listening_draw.cpp
include/midigenesis/export/loudness_bs1770.h       # new: integrated loudness + coefficients (Qt-free)
src/export/loudness_bs1770.cpp
include/midigenesis/analysis/listening_excerpt.h   # new: excerptStart, sectionAtBar
src/analysis/listening_excerpt.cpp
include/midigenesis/analysis/blind_listening.h     # extend: start offset, pad, keep-silence, fade-in (default off)
src/analysis/blind_listening.cpp
src/cli/studio_listen.cpp                          # new: studio listen packet|unblind
src/cli/studio_listen_sheet.cpp                    # new: sheet v2 parse + counts
src/cli/studio_core.h                              # extend: trailing Host::synthBackend factory
src/cli_ws/studio_host.cpp                         # extend: FluidSynth injection
tools/evidence/listening_check.cpp                 # new: mg_evidence listening-check + leak scan
tests/analysis/listening/ (draw, excerpt, sections) ; tests/export/loudness/ ; tests/cli/studio/listen/ ;
tests/evidence/listening_check/ ; resources: planted CSVs + draw-expectations.json
docs/lab/engineering/research/register/sources/S883.json (upgrade), S1261.json (new libebur128)
```

**Structure Decision**: pure functions in mg_core units (analysis, export); commands in the existing Qt-free studio
family and mg_evidence; the only Qt-side change is the ws host's backend injection.

## Slices (each at most 3 h)

| Slice | Content | FR / tests | Est. |
|---|---|---|---|
| S1 Draw | listening_draw (validation, streams, partial FY, codes, collision redraw, digests), planted CSV sets and pinned draw_codes.py expectations | FR-003..008; b5 tests 1-2, SC-001 | 2.5 h |
| S2 Loudness | loudness_bs1770 (coefficients, K-weighting, gating, blocks), source register S883 + S1261 | FR-012, FR-013; tests 16-22, SC-002 | 2.5 h |
| S3 Excerpt | excerptStart, sectionAtBar, blind_listening extensions (default off) | FR-009, FR-010, FR-014; tests 3-7, 14, 23 | 2.5 h |
| S4 Packet inputs | `studio listen packet` config, refusals, holdout/key-inside/exists, bin-manifest check, Host synth seam + ws injection, renderer refusals | FR-001, FR-002, FR-011, FR-024; tests 8-11, US6 | 2.5 h |
| S5 Packet outputs | pipeline wiring (draw -> key -> staging renders -> WAV -> LUFS), names, README, sheet v2, m3u8, manifest, key, build.log, provenance, mtimes | FR-015..019, FR-025; tests 1, 4, 12, 26 | 3 h |
| S6 Unblind | sheet v2 parser, counts, halves, time stamps, defects, --of-record | FR-022, FR-023; tests 13, 24, 25, 27 | 2.5 h |
| S7 Check | `mg_evidence listening-check` with leak scan; CLI reference and catalog entries; targeted tests | FR-020, FR-021; SC-003, SC-006 | 2.5 h |

Order: S1, S2, S3 are independent; S4 after S3's headers; S5 after S1-S4; S6 and S7 after S5's key format.

## Complexity Tracking

None.
