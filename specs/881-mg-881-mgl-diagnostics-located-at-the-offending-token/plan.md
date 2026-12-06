# Implementation Plan: MGL diagnostics located at the offending token

**Branch**: `feat/mg-763-768-auto-cli-mglfix` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/881-mg-881-mgl-diagnostics-located-at-the-offending-token/spec.md`

## Summary

The text parser records, beside the document, the source position of every token it reads under the JSON pointer of the
plan part the token belongs to (`Document::spans`, plus `Document::nameSpans` for map keys such as parameter names). The
later stages already report a JSON pointer (`Diagnostic::path`) for every diagnostic; a central step
`locateAtTokens(doc, diagnostics)` replaces the statement-level location by the position of the deepest recorded pointer
that is the diagnostic's path or a prefix of it. It runs at the end of `validateSemantics` (semantic, harmony, motif,
arrangement, patch rules), `buildTimeline`, `previewCompile` and `compile`. A few sites whose seeded span is not the part
the pointer names set the location themselves from the side table (parameter names, cycle references, tempo positions
before the pickup); the central step leaves a location that is already a recorded token alone. JSON input and documents
built in code have empty tables, so nothing changes for them. The census is re-run with `--write`.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64)

**Primary Dependencies**: mg_core mgl (parser, semantic, harmony, motif, arrangement, patch, timeline, preview, compiler,
diagnostic census)

**Storage**: none (side table in memory only; never serialized)

**Testing**: `core.r6_mgl_diag_locators` (new mg_core_tests program in tests/r6/mgl/diagnostics/locators_check.cpp with a
baseline file tests/r6/mgl/diagnostics/locator-baseline.json generated from the census before the change),
`core.r6_mgl_diag_quality` (committed report regenerated), `core.r6_mgl_diag_registry`,
`governance.r6_mgl_diag_registry_fresh`; the MGL suites in the full Release ctest

**Target Platform**: Windows x64 | **Project Type**: library + tests

**Performance Goals**: parse cost grows by one map insert per located token; census run time within its 900 s timeout

**Constraints**: Qt-free core; diagnostic codes, messages, hints and JSON pointers unchanged; canonical JSON, formatter and
`sameAst` unchanged; census seeds and scoring unchanged

**Scale/Scope**: about 40 error codes across six stages

## Constitution Check

I toolchain PASS; II offline deterministic PASS; III no new engine, existing checks unchanged PASS; IV no MIDI change PASS;
V test-first (baseline and locator test before the parser change) PASS; VI honest records (generated report, seeds
untouched) PASS; VII no data or credentials PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/mgl/ast.h            (Document::spans, nameSpans; tokenSpan(), nameSpan(), locateAtTokens())
src/mgl/ast_json.cpp                     (tokenSpan, nameSpan, locateAtTokens definitions)
src/mgl/parser.cpp                       (records spans while parsing)
src/mgl/semantic.cpp                     (locateAtTokens at the end of run(); parameter-name sites)
src/mgl/arrangement.cpp                  (parameter-name sites of overrides)
src/mgl/motif.cpp                        (cycle located at the closing reference)
src/mgl/timeline.cpp                     (locateAtTokens on the result; before_start at the beat)
src/mgl/preview.cpp, src/mgl/compiler.cpp (locateAtTokens on the returned diagnostics)
tests/r6/mgl/diagnostics/locators_check.cpp, locator-baseline.json
tests/core/CMakeLists.txt                (core.r6_mgl_diag_locators)
docs/lab/engineering/rounds/round6/mgl-diagnostic-quality.md (regenerated)
```

## Design

Pointer map recorded by the parser (value token unless noted): `/ppq`, `/pickup`, `/key/tonic`, `/key/mode`;
`/tempos/i/bpm`, `/tempos/i/at` (bar number), `/tempos/i/at/bar`, `/tempos/i/at/beat`; `/meters/i/numerator`,
`/meters/i/denominator`, `/meters/i/bar`; `/sections/i` and `/sections/i/name` (name), `/bars`, `/type`, `/energy`,
`/energy_to`, `/tension`, `/harmony`; `/harmonies/i/name`, `/harmonies/i/bars` (first element), each element
`.../bars/j` (first chord or `[`), chord `.../bars/j/c`, group `.../bars/j/bars/...` and `.../repeat`, `/voicing`,
`/cadences/k` (type word), `/cadences/k/bar`, `/modulations/k` (MODULATE keyword), `/modulations/k/key[/tonic|/mode]`,
`/modulations/k/bar`, `/locks/k` (first number), `/locks/k/from`, `/locks/k/to`; `/themes/i` and `/name` (name),
`/from`, `/motif` and `/motif/k`, `/rhythm` and `/rhythm/k`, `/intervals` (INTERVALS keyword), `/intervals/start`,
`/development`, `/transforms/k` (op word); `/phrases/i` and `/name`, `/items/j` and `/items/j/ref`, `/items/j/rest`,
`/items/j/transforms/k`; `/tracks/i` and `/name` (name), `/instrument`, `/density`, `/engine`, `/role`, `/follow` and
`/follow/target` (target), `/register/low`, `/register/high`, `/theme`, `/variation`, `/params` (first PARAM keyword),
`/params/<name>` (value; name in nameSpans), `/sections/k`, `/channel`, `/program`, `/overrides/k` (IN keyword),
`/overrides/k/section`, and the override items as for tracks; `/patches/i` (first region bar), `/patches/i/track`,
`/patches/i/from`, `/patches/i/to`, `/patches/i/ops/k` (op keyword) and their argument tokens.

Lookup: `tokenSpan(doc, path, fallback)` returns the span of the longest prefix of `path` (whole pointer segments) that is
recorded, else `fallback`. `locateAtTokens` applies it to every diagnostic whose path is non-empty and whose location is not
already a recorded token position.

Per-site rules: `mgl.sem.unknown_param` and `mgl.sem.param_range` use the parameter name (nameSpans);
`mgl.motif.cycle` uses the item of the first phrase that references the next member of the cycle;
`mgl.time.before_start` uses the beat token. `mgl.motif.too_deep` is reported at the phrase where depth overflows, while the
seeded span is the use site in a track; relocating it would change which statement reports the error, so it stays as is
(the motif target is met without it).

## Assumptions

- The census window rule (same line; columns from the token before to the token after the seeded span) is the meaning of
  "next to".

## Golden change note

- Unit expectation changed (FR-007 change note): tests/unit/test_mgl_semantic.cpp `locationsAndPaths` now expects the unknown-theme diagnostic at the THEME name token (line 4, column 9) instead of the TRACK statement line 3; path and code unchanged.
- No golden changed: the 95 MGL suites (`core.r6_mgl_*`, `mgl.*`, `cli.mgl_*`, `governance.r6_mgl_*`) pass with no golden edit.

## Known issues

- Analyze 2026-12-06 (preamble S6): 1 HIGH fixed (FR-008 asked every code of the six stages to be located while Edge
  Cases exempt `mgl.motif.too_deep`; FR-008 now names the exception). MEDIUM: warnings are relocated by the same central
  step and are outside the targets; the locator test still compares warning rows with the baseline so none regresses.
  LOW: T005 lists pointer groups by reference to the plan's Design instead of one task per statement.
- Implement 2026-12-06: regenerated census error Q2 2900/2925 (0.991; was 2000/2925): arrangement 100/100, harmony 200/200,
  motif 175/200 (only `mgl.motif.too_deep` unlocated, as specified), patch 125/125, semantic 335/335, time 200/200; Q1, Q3,
  Q4 unchanged (3000/3000, 1726/2020, 2300/3000). Two warnings (`mgl.arr.channel_conflict`, `mgl.compile.unrealized`) are
  about a whole track and moved to the channel or theme token under the central step; they now name the track (its name
  token) so the baseline holds (lead decision, reversible).

## Complexity Tracking

None.
