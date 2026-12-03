# Implementation Plan: Whole-melody metrics

**Branch**: `feat/mg-617-whole-melody-metrics` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/617-mg-617-whole-melody-metrics/spec.md`

## Summary

Replace the "first Lead track" melody line with one shared melody authority that merges every Lead-role track (top
note per onset), or, without a lead, every non-Bass theme-carrying track, or as a last resort the old highest-mean
track; report the source (kind, tracks, "no Lead-role track" note) in metric explanations and in `analyze` JSON. Add
`THEME <name>` to MGL section overrides (`IN <SECTION> { THEME X }`) through AST, parser, formatter, JSON form, schema,
semantic checks, arrangement cells, compiler, preview, theme retiling and generated docs. The oracle is the lab
calculation `docs/lab/songs2/melody.py`, run read-only on compiled lab plans.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX), Python 3 for reference values only
**Primary Dependencies**: none new; mg_core only (src/analysis, src/mgl); CLI JSON in src/cli/main.cpp
**Storage**: none (pure functions over Composition / Document)
**Testing**: doctest unit suites (tests/unit/test_analysis.cpp, test_mgl_*.cpp), Qt-free core check
(tests/core_standalone/mgl_check.cpp), CTest drift tests for generated MGL docs and metric docs
**Target Platform**: Windows x64
**Project Type**: native library + CLI
**Performance Goals**: melody line O(n log n) in melody notes (ordered map)
**Constraints**: core stays Qt/network-free; pinned MIDI hashes unchanged for plans without the new form
**Scale/Scope**: ~12 source files, 3 generated docs, 2 metric docs

## Constitution Check

- Qt-free core: all logic in src/analysis and src/mgl (mg_core). PASS
- Offline default / no network / no provider: no I/O added. PASS
- Locks, transactions, workspace: the override only changes which notes a plan compiles; retiling keeps using the
  existing transactional `replaceRegion` path with lock checks. PASS
- No fabricated evidence: reference numbers produced by running the lab script on real compiles; no listening claims. PASS
- Preserve fixtures: baseline metric fixture and pinned MIDI checked by existing tests; any change recorded. PASS
- MGL grammar changes covered by format/JSON/parse round-trip tests and generated docs. PASS

## Design

### Melody authority (src/analysis)

`include/midigenesis/analysis/analysis.h`:

```cpp
enum class MelodySourceKind { Lead, Theme, Fallback, None };
struct MelodySource {
    MelodySourceKind kind = MelodySourceKind::None;
    std::vector<std::string> tracks;   // track names in score order
    std::string note;                  // e.g. "no Lead-role track; merged theme tracks HORNS, VIOLINS"
};
MelodySource melodySource(const Composition& c);
std::vector<Note> melodyNotes(const Composition& c);   // merged line, top note per onset, onset order
std::string melodySourceKindName(MelodySourceKind k);  // "lead" | "theme" | "fallback" | "none"
```

`detail::melodyLineOf` (metric_interval.cpp) and analysis.cpp `melodyLine` both delegate to `melodyNotes`. Rules:
Lead = pitched, non-empty, role Lead (all of them). Theme = pitched, non-empty, role not Bass, any note with a
non-empty motifId. Fallback = highest mean pitch (first on ties), unchanged. Ties at one onset: highest pitch; equal
pitch keeps the first track in score order. Melody explanation suffix: " [melody: lead tracks A, B]" / " [melody: no
Lead-role track; theme tracks ...]" / " [melody: no Lead-role track; highest track X]". Unknown reason with no source:
"no melody track". range_usage explanation already says "range N semitones" (raw).

CLI `analyze`: adds `"melodySource": {"kind", "tracks", "note"}`.

Metric registry: formula/scope strings for the baseline melody metrics and the interval family `kLine` updated to the
new line definition; regenerate docs/metrics with `metric_tool write-docs`.

### MGL override THEME (src/mgl)

- ast.h: `SectionOverride::theme` (`std::optional<std::string>`).
- lexer: THEME already a keyword. parser: `kOverrideItems` gains THEME; hint text lists it; duplicate THEME → existing
  duplicate_item.
- format.cpp: emits `THEME <name>` after ENGINE (canonical order ENGINE, THEME, DENSITY, PARAM, VARIATION, MUTE).
- ast_json.cpp + schema.cpp: `"theme"` identifier in the override object (both directions).
- semantic.cpp: unknown override theme/phrase → `mgl.sem.unknown_reference` with nearest-name hint.
- arrangement.h/.cpp: `ArrangementCell::theme` = override theme, else track theme; `cell.engine` = override engine,
  else (override theme set) "", else track engine.
- compiler.cpp: tiling reads `cell.theme`; hasMaterial true for any cell theme; `reportUnrealized` notes override
  ENGINE+THEME; phrase placement check also counts override themes. Tiled notes tagged with the cell theme (MG-615).
- preview.cpp: theme cells read `cell.theme`.
- transaction.cpp: `cellEngine` returns "" for theme-override cells; retile uses the per-section theme.
- coverage.cpp: row `override.theme` (Compiled, MG-617). Regenerate docs/mgl/coverage-matrix.md,
  mgl-1.schema.json, model-reference.md (examples.cpp text) via `midigenesis mgl coverage|schema|examples --out`.
- docs/mgl/README.md: document the form.

### Fixture / oracle

- Reference values: compile docs/lab/songs2/*_H.mgl and *_E.mgl (seed 1) into the scratchpad with the slot's
  Release CLI, run `python -I docs/lab/songs2/melody.py PROJ TRACKS...` (tracks = the plan's melody track names, as
  build.py does) and `midigenesis analyze PROJ`; record both in .autonomy/evidence/MG-617/reference-compare.txt.
- Unit oracle (no lab dependency): an in-test two-lead composition whose expected values are computed by hand with
  the lab formula; a compiled MGL plan with `IN CHORUS { THEME ... }` and the same plan with the chorus theme edited.

## Project Structure

```text
include/midigenesis/analysis/analysis.h     MelodySource API
src/analysis/analysis.cpp, metric_interval.cpp, metric_registry.cpp, metric_families.h
src/cli/main.cpp                              analyze melodySource
include/midigenesis/mgl/ast.h, arrangement.h
src/mgl/parser.cpp, format.cpp, ast_json.cpp, schema.cpp, semantic.cpp, arrangement.cpp, compiler.cpp,
        preview.cpp, transaction.cpp, coverage.cpp, examples.cpp
docs/mgl/*, docs/metrics/*
tests/unit/test_analysis.cpp, test_mgl_*.cpp, tests/core_standalone/mgl_check.cpp
```

**Structure Decision**: existing single-project layout; no new targets.

## Complexity Tracking

None. Shared-file edits (MGL grammar files, metric registry) are minimal and reported for merge coordination with
MG-615/619/621.
