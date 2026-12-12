# Implementation Plan: Read-only region context with harmonic and rhythm joins

**Branch**: `round8/mg-1059-1071-regen` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1061-mg-1061-read-only-regioncontext-harmonic-rhythm/spec.md`

## Summary

A new Qt-free unit `generators/region_context` builds a read-only `RegionContext` (one-bar window each side of an
MG-1059 scope: boundary chords, the regenerated track's nearest notes, other-role onsets, availability with reason) and a
`JoinDiagnostic` (harmonic: prepared/resolved/interval; rhythm: entry offset, pickup overlap, accent tick and distance)
for any (song, scope, track). `RegenSpec` gains `bool contextAware = false`; when set, `regenerateRegion` (MG-1059)
generates the basic fresh notes with the same seed, then `applyContext` delays or drops entry notes that start inside a
same-track pickup and retargets the last fresh note in the final beat to the nearest chord tone, before MG-1059's
collision rule and post-check run unchanged. Context off = byte-identical to MG-1059.

## Technical Context

**Language/Version**: C++20, Qt-free mg_core
**Primary Dependencies**: MG-1059 contract (RegenScope, regenerateRegion, collision rule, post-check); core TimeMap
(bar/beat ticks, signature at a tick), ChordEvent pitch classes, theory::defaultInstrumentFor
**Storage**: none
**Testing**: `core.region_context_standalone` (new): cadence fixture, pickup/accent fixture, three empty-context
fixtures, parity (context off) against MG-1059 results
**Target Platform**: Windows x64 of record
**Project Type**: core library addition
**Constraints**: no new module edge (generators -> core/theory only); read-only context (const inputs); implement after
MG-1060 per the group order
**Scale/Scope**: about 250 lines product, about 350 lines test

## Constitution Check

| Principle | Status |
|-----------|--------|
| II Deterministic core | Pass: no randomness beyond the MG-1059 seed; context rules are deterministic. |
| III Modular engines | Pass: current generator family, no search (R8F15). |
| V Test-first | Pass: hand-written expected boundary values before code. |
| VI Honest quality | Pass: diagnostics descriptive, no arm ranking (FR-005). |

Post-design re-check: Pass.

## Project Structure

```text
include/midigenesis/generators/region_context.h   # RegionContext, ContextSide, JoinDiagnostic, buildRegionContext,
                                                  # joinDiagnostic, applyContext (new)
src/generators/region_context.cpp                 # (new; listed in the generators unit sources)
include/midigenesis/generators/edit.h             # RegenSpec.contextAware; RegenReport context counts
src/generators/edit.cpp                           # call applyContext between generation and the collision rule
tests/core_standalone/region_context_check.cpp    # (new)
tests/regen_scope.cmake                           # registration line (file of MG-1059)
```

## Design

1. **Window**: before = [max(0, barToTick(startBar-1)), a); after = [b, min(songEnd, barToTick(endBar+1))) where
   songEnd = latest note end or chord end; a side is `unavailable` with `song_start` (startBar == 0), `song_end`
   (b >= songEnd), or `empty_window` (no chord and no note in its window).
2. **Context contents**: chord sounding at a (before side) and at b (after side; a chord starting at b counts), the
   regenerated track's last note starting before a (and its end) and first note starting at or after b, other tracks'
   onsets in each window (sorted, unique).
3. **applyContext(fresh, ctx, track range, retained)**: (a) for each fresh note with onset < pickupEnd (pickup = same
   track note starting in the before window with end > a): delay to pickupEnd if `next fresh onset - pickupEnd >= 30`
   (duration trimmed to keep the next onset), else drop; counts `delayed`, `dropped`. (b) last fresh note with onset >=
   lastBeatStart (beat = 4*PPQ/denominator of the signature sounding at the last-beat position): pitch -> nearest chord tone of the chord sounding at
   its onset (tie -> lower), only if inside the track range and not colliding with a retained same-pitch note; else
   `target_skipped`. (c) both sides unavailable/empty: return fresh unchanged, flag `context_unavailable`.
4. **joinDiagnostic(song, scope, track)**: FR-003/FR-004 fields; `no_chord`, `no_following_note` markers; accent =
   earliest onset of another track in [b, b + beat).
5. **Parity**: `contextAware == false` skips steps 3-4 entirely in regenerateRegion.

## Tests

| Scenario | Check |
|---|---|
| US1, SC-001 | cadence fixture (G7 locked bar 8, C bar 9), both arms seed 7: locks/outside identical (MG-1059 checkScopedResult), context last note pc in {G,B,D,F}, diagnostic fields equal hand values for both arms |
| US2, SC-002 | pickup at bar 4 beat 4.5 (tick from table), accent kick+bass at bar 9 beat 1: context entry >= pickup end, no note past b, paired event table equals expected |
| US2-3 | basic arm with overlapping entry: diagnostic `overlaps_pickup = true`, no refusal |
| US3, SC-003 | scope at bar 0, scope ending at song end, empty window: reasons, context == basic bytes, `context_unavailable` |
| SC-004 | context off: canonicalEventHash equal to MG-1059 result for 3 fixtures |
