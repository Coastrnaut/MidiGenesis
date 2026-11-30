# Implementation Plan: MG-278 Crossover catalog

**Branch**: `worktree-agent-aa0a7f043a17cf4b0` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `include/midigenesis/evolution/crossover_catalog.h` and Qt-free `src/evolution/crossover_catalog.cpp` with
`crossoverWithProvenance(a, idA, b, idB, kind, rng, options)`. It aligns B to A (ppq/meter check, tonic
transposition, role pairing, section/bar mapping), replaces editable A material in the chosen unit with
aligned B material, repairs (clip, octave fold, same-pitch overlap, velocity clamp, harmonic snap, motif scale
snap), validates, and returns the child with note and chord origins, provenance spans and repair notes. The
round-1 `crossover()` and `evolve()` are untouched.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core (`score.h`, `validate.h`, `random.h`, `theory.h`, MG-277 `inLockedSection`)

**Storage**: none (provenance summary also written to child metadata `lineage` and `crossover.spans`)

**Testing**: new QtTest `test_crossover_catalog`: property test over 5 kinds x 4 parent pairs x 25 seeds (validity, A form/key/meter kept, origin per note and chord, exact origin formulas), lock fixtures, negative tests, determinism; `test_evolution` unchanged.

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: O((nA + nB) log n) per crossover; the 500-child property test runs in seconds

**Constraints**: deterministic; child <= 200 000 notes; no Qt / network

**Scale/Scope**: 1 header, 1 source, 1 test, docs section

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass |
| III Modular engines | Pass (evolution -> core/theory only) |
| IV MIDI correctness / locks | Pass: A locks preserved, child validated before return |
| V Test-first | Pass: red log `.autonomy/evidence/MG-278/red-phase-build.log` |
| VI Honest quality | Pass: no quality claim |
| VII Provenance | Pass: note-level origins; sources S049/S050 (register) |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/evolution/crossover_catalog.h  # CrossoverKind, NoteOrigin, ChordOrigin, ProvenanceSpan, CrossoverOptions, CrossoverChild, crossoverWithProvenance, kind names
src/evolution/crossover_catalog.cpp
tests/unit/test_crossover_catalog.cpp
docs/evolution/mutation-catalog.md                 # + crossover section
```

## Design

1. Checks: ppq and meter list equal -> else incompatible; option track range -> bad_options.
2. Pairing: for A track i in order, first unused B track with the same role.
3. Bar map `bBarOf(aBar)` per clarification 1; shift = A bar tick - B bar tick.
4. Units: section (A sections), phrase (bar spans of A phrases on the track), rhythm (A section on the track),
   harmonic (A section, chords), motif (single A bar on the track). Eligible units have editable A material and
   aligned B material; seeded choice.
5. Insert: B notes with onsets in the aligned B bar -> onset + shift, pitch + transposition (motif: own
   transposition; rhythm: A pitch sequence), duration clipped at the end of the A bar span unit, then fold
   into the role range and fix same-pitch overlaps among inserted notes; origins recorded.
6. Repair harmonic notes; validate; size check; write metadata.

## Complexity Tracking

None.
