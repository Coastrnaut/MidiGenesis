# Implementation Plan: MG-284 Blind listening protocol

**Branch**: `worktree-agent-a1d3e992cc6fb61ad` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `include/midigenesis/analysis/blind_listening.h` and Qt-free `src/analysis/blind_listening.cpp` (namespace
`mg::blind`): design validation; `prepareStimulus` (offline render with the single instrument set, trim/pad to
the exact length, linear fade-out, RMS matching with a peak ceiling); `buildStudy` (complete-set, instrument and
length checks, seeded unique codes from a vowel-free alphabet, per-rater schedules randomized independently with a
feasibility-checked rebuild so no two neighbours share a prompt, optional reverse pairs, position diagnostics);
`manifestJson` / `keyJson` / `ratingFormCsv` / `writeStudyPackage`; `parseFilledForm` and `exportData` (locked
forms only, long-format CSV/JSON with provenance and eligibility). New documentation
`docs/protocol/blind-listening.md` describes the procedure and restates the preregistered analysis; the frozen
preregistration, its index and the human-evidence record are not modified.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core: `audio::render`, `encodeWav16`, `kInstrumentSetId`; core RandomStream, Json, sha256, `writeTextAtomic`; `midi::writeFileAtomic` for binary files

**Storage**: study folder: manifest.json, stimuli/CODE.wav, forms/RATER.csv, sealed/key.json

**Testing**: QtTest `test_blind_listening`: scales equal the frozen preregistration (read-only); trim length, RMS within 0.05 dB, fade, peak ceiling, independent RMS oracle; codes, schedules (complete, no neighbour shares a prompt, orders differ), manifest free of arms/seeds/participants, determinism; reverse pairs exact balance; design/set/instrument/length/infeasible errors; forms (blank refused, bad rating, wrong rater, bad provenance), not-locked, duplicate rater, synthetic export labelled not human evidence; package files and WAV length/hash; human-evidence record still pending

**Target Platform**: Windows x64 native

**Project Type**: core library + protocol documentation

**Performance Goals**: 6 two-second stimuli prepared and packaged in well under a second in Release

**Constraints**: design limits per spec edge cases; no participant data; no holdout reads

**Scale/Scope**: 1 header, 1 source, 1 test, 1 new protocol document, research note

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: offline renderer, seeded codes and orders |
| III Modular engines | Pass: new module; MG-093 sessions unchanged |
| IV Locks | N/A |
| V Test-first | Pass: red log `.autonomy/evidence/MG-284/red-phase-build.log` |
| VI Honest quality | Pass: no study run, no ratings reported, synthetic test data labelled, human evidence stays pending |
| VII Provenance | Pass: preregistration v1 referenced, not modified; S037/S038/S034/S040 cited; RMS method stated |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/analysis/blind_listening.h
src/analysis/blind_listening.cpp
tests/unit/test_blind_listening.cpp
docs/protocol/blind-listening.md                # new; frozen protocol files untouched
docs/research/round2-musical-intelligence.md    # + MG-284 note
```

## Complexity Tracking

None.
