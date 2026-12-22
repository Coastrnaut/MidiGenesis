# Implementation Plan: A plan that ends exactly on a cue time (MG-2339)

**Branch**: `feat/spec-ahead-5` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add an optional document statement `CUE <seconds> SECONDS` to MGL (AST `Document::cueSeconds`), carried through the
parser, canonical JSON, formatter, schema, grammar and the diagnostic registry like MG-3756's `ARRANGE ENERGY`. The
timeline (src/mgl/timeline.cpp, "Tempos." block near line 242) adds one tempo at the last section's first bar so the
song ends within 1 ms of the cue, or reports `mgl.cue.unreachable`. `midigenesis mgl inspect` (src/mgl/preview.cpp,
previewJson) adds section seconds (from `ArrangementSection::startSeconds/endSeconds`, include/midigenesis/mgl/arrangement.h)
and a `cue` object only when a cue is set.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (mgl) | **Storage**: MGL text/JSON (new optional
field) | **Testing**: CTest `backlog.r8_066.ac01` (tests/core_standalone/mg2339_cue_check.cpp, registered in
tests/core/CMakeLists.txt beside the `mgl.*` checks) plus the existing MGL parser/format/schema suites | **Target
Platform**: Windows of record, Linux, macOS | **Project Type**: desktop + CLI | **Performance Goals**: no measurable
compile-time change (one extra tempo) | **Constraints**: offline, deterministic, byte-identical without a cue |
**Scale/Scope**: about 2.5 h

## Constitution Check

II offline/deterministic: PASS. IV verified MIDI correctness: the end time is read back from the exported tempo map;
PASS. V planted fault (cue ignored) must fail; PASS. MGL changes keep historical fixture hashes (no cue in any existing
fixture); PASS. Evaluation rules: no metric, score, registry or CHART change; PASS.

## Project Structure

```text
include/midigenesis/mgl/ast.h            # Document: std::optional<double> cueSeconds; SourceLocation cueLoc
src/mgl/lexer.cpp, src/mgl/parser.cpp    # CUE <number> SECONDS (once, before the first SECTION)
src/mgl/ast_json.cpp                     # "cue_seconds" read/write (written only when set)
src/mgl/format.cpp                       # line "CUE 42.5 SECONDS" after the tempo lines
src/mgl/semantic.cpp                     # range 0 < cue <= 3600, <= 3 decimals -> mgl.value.range
src/mgl/timeline.cpp                     # fit tempo at the last section's first bar; mgl.cue.unreachable
src/mgl/preview.cpp                      # inspect JSON: section seconds + cue object (cue plans only)
src/mgl/direction_effects.cpp            # effect entry "/cue_seconds" like "/arrange"
docs/mgl/mgl-1.schema.json, docs/mgl/grammar/mgl-1.grammar.json, resources/mgl/diagnostics.json
tests/core_standalone/mg2339_cue_check.cpp (new), tests/core/CMakeLists.txt
```

**Structure Decision**: the fit lives in the timeline because the tempo map and the section bar positions are built
there; the compiler and exporter then read one ordinary tempo change, so the SMF writer is unchanged.

## Fit rule

Let E0 be the end time with the plan's own tempos, S the start time of the last section, T0 the tempo in force there
and L0 = E0 - S the last section's nominal length. The fit tempo is T = T0 * L0 / (cue - S) when no tempo change lies
inside the last section; otherwise only the span up to the first inner change is rescaled and the rest stays. Refuse
when cue <= S, when T is outside 20..400 BPM, or when |T/T0 - 1| > 0.15; the message names T (3 decimals) and the
nearest last-section bar count n such that the tempo needed for n bars is within 15% of T0. The tempo is rounded to
whole microseconds per quarter; the residual must be <= 1 ms (asserted).

## Complexity Tracking

None.
