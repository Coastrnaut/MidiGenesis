# Implementation Plan: MG-204 Music theorist role

**Branch**: `worktree-agent-a57c2f0b3686466cf` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `include/midigenesis/orchestration/theorist.h` and the Qt-free `src/orchestration/theorist.cpp`.

`reviewHarmony(snapshot, options, ctx)` builds the plan timeline (`mgl::buildTimeline`) and the harmony
realization (`mgl::realizeHarmony`) to find the key in force per chord start. For every score chord event it
derives the bar from the time map, the section, the roman numeral and function relative to the key's scale (with
the harmonic-minor leading tone), and diatonic membership. It then emits findings:

- secondary dominant (resolving: exception; not resolving: warning)
- modal mixture (exception)
- non-diatonic chord (warning, nearest diatonic suggestion)
- dominant-to-predominant retrogression (warning, tonic suggestion)
- static harmony (info)
- section-end cadence against the plan's cadence goal (info, or warning when the goal is missed)
- tonal target (warning with tonic suggestion; exception for an open-ending constraint)

`theoristProposal` maps the suggestions back to (harmony, harmony bar) through the realization and emits MG-202
revise_chord transactions, skipping any harmony bar that has a locked occurrence. An optional provider commentary
uses the MG-203 `askProvider` with symbolic findings only.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core only: `theory::parseChordSymbol/findScale/scalePitchClasses/makeChord/spellPitchClass`, `mgl::buildTimeline/realizeHarmony/expandHarmonyBars`, MG-202 state, MG-203 role contract

**Storage**: none

**Testing**: QtTest `test_orch_theorist` with the original fixture `tests/fixtures/orchestration/theorist_project.mgl` (planted events), inline MGL for modulation and clean cases; scripted mock for the commentary; standalone step in `core.orchestration_standalone`

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: linear in chord count; a 20-minute plan (about 600 chords) reviews in well under 1 s

**Constraints**: read-only, deterministic, no Qt, no transport; findings identical with or without a provider

**Scale/Scope**: 1 header, 1 source, 1 suite, 1 fixture, 1 standalone step, docs

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: review offline; provider adds optional commentary only |
| III Modular engines, safe integrations | Pass: uses public theory and MGL APIs; no owned module changed |
| IV MIDI correctness | Not affected (proposals go through MG-159 transactions) |
| V Test-first | Pass: red build at `.autonomy/evidence/MG-204/red-phase-build.log` |
| VI Honest quality | Pass: style-relative wording; exceptions explained, not judged |
| VII Provenance | Pass: S016, S006, S018, S001 from the register; original rule wording; original fixture |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/theorist.h      # new
src/orchestration/theorist.cpp                    # new
tests/unit/test_orch_theorist.cpp                 # new
tests/fixtures/orchestration/theorist_project.mgl # new (original)
tests/core_standalone/orchestration_check.cpp     # + theorist step
docs/orchestration/music-theorist.md              # new
```

## Complexity Tracking

None.
