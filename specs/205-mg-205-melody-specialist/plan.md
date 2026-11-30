# Implementation Plan: MG-205 Melody specialist

**Branch**: `worktree-agent-a57c2f0b3686466cf` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `include/midigenesis/orchestration/melody_specialist.h` and the Qt-free `src/orchestration/melody_specialist.cpp`.
The API:

- `generateHooks`, `generatePhraseArcs` and `generateContrasts` draw seeded attempts (`mg::RandomStream` substreams,
  deterministic). Each attempt builds a rhythm from the cell vocabulary and scale-degree pitches (gap-filled walk,
  interpolated arc, opposite-direction walk), filters on the kind's constraints, scores with the MG-225
  `gen::expect::lineExpectancy`, deduplicates by `mgl::motifIdentity` and ranks.
- `reviseTheme` keeps locked and head positions and rests fixed. It varies the free notes by scale steps, snaps them
  to scale and range, applies the apex raise and tonic ending, smooths leaps, and verifies every constraint. Static
  infeasibility (a locked non-tonic ending, locked neighbours leaping too far, nothing free to raise) is refused
  with a reason.
- The relation helpers are `headPreserved`, `lockedPreserved` and `contourCorrelation`.
- `themeNotes` reads the snapshot motif library. `melodyProposal` builds an MG-159 replace_motif transaction
  authored by `melody_specialist`.
- Provider hooks use the MG-203 `askProvider` with a symbolic payload and validation.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core only: `theory::findScale/degreeToPitch/snapToScale/degreeOf/inScale/spellPitchClass`, `gen::expect::lineExpectancy` (MG-225), `mgl::motifIdentity/Duration`, `mg::RandomStream`, MG-202 state, MG-203 role contract

**Storage**: none

**Testing**: QtTest `test_orch_melody` (independent oracles: scale membership via the pitch-class set, rational length sums, note-by-note head/lock comparison); MG-202 fixture for proposals; scripted mock for provider hooks; standalone step

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: at most 8 x candidates attempts per request; each attempt linear in note count

**Constraints**: deterministic; no Qt, no transport; no copied melodies

**Scale/Scope**: 1 header, 1 source, 1 suite, 1 standalone step, docs

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass |
| III Modular engines, safe integrations | Pass: reuses the MG-225 expectancy model and MGL motif identity; no owned module changed |
| IV MIDI correctness | Not affected (proposals compile through MG-159) |
| V Test-first | Pass: red build at `.autonomy/evidence/MG-205/red-phase-build.log` |
| VI Honest quality | Pass: scores are model estimates, not listening results |
| VII Provenance | Pass: S003, S004, S005, S006 from the register; original rules; no melody or corpus |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/melody_specialist.h # new
src/orchestration/melody_specialist.cpp               # new
tests/unit/test_orch_melody.cpp                       # new
tests/core_standalone/orchestration_check.cpp         # + melody step
docs/orchestration/melody-specialist.md               # new
```

## Complexity Tracking

None.
