# Implementation Plan: Industrial kit keymap for the silent and length guards (MG-3685)

**Branch**: `feat/mg-3684-3685-industrial` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3685-mg-3685-industrial-kit-keymap/spec.md`

## Summary

Pin the full4 industrial keymap (mg.kit.keymap/1, 18 lanes, hashed sources) as an embedded manifest resource; add
`profileKeymap("industrial")` to the must-sound core; let `studio sound check` take `--keymap-profile industrial`;
let accept.py take `--keymap-profile industrial` (same file, manifest sha256 checked); prove product/oracle parity on
planted industrial cases.

## Technical Context

**Language/Version**: C++20; Python 3.12 (`python -I`) for accept.py and the parity test
**Primary Dependencies**: mg_core must_sound (MG-3678), the embedded text table (MG-3654), review_evidence (oracle)
**Storage**: one tracked JSON under resources/kit/keymaps/, embedded at build time
**Testing**: core test (profile lookup, hash equals manifest, unknown profile refused), CLI CTest for the profile
option, Python parity test on planted industrial MIDI, accept.py unit cases
**Target Platform**: Windows x64 of record; Linux and macOS development builds
**Project Type**: desktop application with CLI and core library
**Performance Goals**: no change (one parse of a 3 KB document)
**Constraints**: Qt-free core; keymap hash equals the oracle fingerprint; no private file committed
**Scale/Scope**: 1 resource, 1 manifest kind, small core and CLI additions, accept.py option, 1 Python test

## Constitution Check

- I Native toolchains: C++/CMake; Python only in scripts/experiments. PASS
- II Deterministic core: embedded bytes, no file reads, deterministic output. PASS
- V Proportionate verification: planted cases, product vs oracle parity. PASS
- VI Honest quality: unmapped lanes and unprobed keys stay unknown (pending), never a pass. PASS
- VII Provenance and privacy: every lane names hashed sources; only derived ranges and hashes committed. PASS

Post-design re-check: PASS.

## Project Structure

```text
resources/kit/keymaps/industrial-full4.json      # the pinned map (new)
resources/MANIFEST.json                          # row kit.keymap.industrial-full4 (kind kit.keymap, embed, mg_core)
cmake/MidiGenesisResources.cmake                 # kind kit.keymap routed to the embedded text table
include/midigenesis/analysis/must_sound.h        # profileKeymap, keymapProfiles
src/analysis/must_sound.cpp
src/cli/studio/studio_sound.cpp                  # --keymap-profile
scripts/experiments/review/accept.py             # --keymap-profile
scripts/experiments/review/tests/industrial_keymap_test.py (new), tests/cli/CMakeLists.txt registration
tests/analysis/must_sound_check.cpp              # profile cases
```

**Structure Decision**: shares the embedded-table route and the manifest change with MG-3684 on the same branch.

## Complexity Tracking

None.
