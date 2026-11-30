# Implementation Plan: MG-155 Exact note directives

**Branch**: `worktree-agent-adefbcd3f17585aff` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `PATCH` statements to MGL v1 (optional `patches` field): a target track, a whole-bar region and ordered
operations (clear, exact note, velocity, articulation, controller, pitch bend). Static rules run in the
semantic pass (`checkPatches`); `applyPatches(composition, doc, timeline)` applies all patches to a copy
of the composition, enforces region bounds and track/note/section/chord locks, and commits only when
everything succeeds (transactional), returning a report.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_core` only — `mgl/ast.h`, `mgl/timeline.h` (positions, bar starts), `mgl/semantic.h` (`pitchToMidi`), `core/score.h` (`Composition`, `Track`, `Note`, `ControlEvent`, `Articulation`), `core/time.h`; tests also `core/validate.h`, `midi/smf.h` (export/import roundtrip)

**Storage**: N/A

**Testing**: `tests/unit/test_mgl_patch.cpp` (QtTest, out-of-line slots): fixture composition `tests/fixtures/mgl/patch/base_composition.json` + `patches.mgl` + hand-computed `oracle.json`; outside-region invariance (whole-composition comparison with region events masked); MIDI write/read + `validateComposition`; lock refusals with unchanged composition; negative manifest `cases.json`; 1,000 seeded random patches; text/JSON equivalence and canonical roundtrip; Qt-free smoke

**Target Platform**: Windows x64 (Debug, Release, core-only)

**Project Type**: library module (`src/mgl`)

**Performance Goals**: 1,000 random patches (with MIDI roundtrip) < 10 s Debug

**Constraints**: no Qt/I/O/network; integer ticks only; historical fixtures byte-identical; note ids allocated from `Composition::nextId`

**Scale/Scope**: 1 header/source pair; edits to ast/json/lexer/parser/semantic; ~12 codes

## Constitution Check

Single score of record — patches edit `mg::Composition` only (PASS); locks enforced transactionally (PASS, hard rule); verified MIDI correctness via writer/reader roundtrip (PASS, principle IV); Qt-free, offline (PASS); test-first (PASS); fixtures preserved (PASS). Post-design: PASS.

## Project Structure

```text
include/midigenesis/mgl/ast.h        # PatchOp, PatchStmt; Document += patches
include/midigenesis/mgl/patch.h      # NEW: PatchReport, PatchResult, checkPatches, applyPatches, articulationFromName
src/mgl/ast_json.cpp                 # schema + canonical JSON for patches
src/mgl/lexer.cpp                    # keywords ARTICULATION, BEND, CC, CLEAR, LENGTH, NOTE, PATCH, VELOCITY
src/mgl/parser.cpp                   # PATCH statement
src/mgl/semantic.cpp                 # calls checkPatches
src/mgl/patch.cpp                    # NEW
tests/unit/test_mgl_patch.cpp        # NEW
tests/fixtures/mgl/patch/            # base_composition.json, patches.mgl, oracle.json, cases.json
tests/core_standalone/mgl_check.cpp  # + MG-155 smoke
specs/147-.../contracts/mgl-ast-v1.md # §9.4
```

## Design Notes

- Region ticks: [timeline.barStart(from), timeline.barStart(to+1)); must equal composition `timeMap.barToTick(scoreBar(from))` and `(scoreBar(to)+1)` (`mgl.patch.timeline_mismatch`).
- Static rules (`checkPatches`): from ≤ to, from ≥ first bar (`mgl.patch.region`); per-op required/forbidden arguments (`mgl.patch.argument`); ranges via `mgl.sem.range` (pitch MIDI 0..127, velocity 1..127, controller 0..127, CC value 0..127, bend −8192..8191); articulation names normal|staccato|legato|accent|tenuto|marcato (`mgl.schema.enum`/`mgl.parse.bad_enum` at load).
- Apply (copy, then commit): unknown track → `mgl.patch.unknown_track`; locked track/section/chord → `mgl.patch.locked_track`/`locked_section`/`locked_chord`; positions via timeline (`mgl.time.*` codes pass through); new events outside region → `mgl.patch.outside_region`; region ops touching locked inside notes with a real change → `mgl.patch.locked_note`; boundary-crossing notes → `mgl.patch.boundary_note` warning; CC/bend replace same type+controller+tick; `Track::sortEvents()` after each patch.
- Report: notesAdded, notesRemoved, notesModified, controlsAdded, controlsReplaced, controlsRemoved, warnings.

## Complexity Tracking

No violations.
