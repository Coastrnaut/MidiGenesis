# Implementation Plan: No silent recorded-only MGL constructs (MG-1401)

**Branch**: `feat/g010-mgl` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

The note-level reports of the compiler's `reportUnrealized` for FOLLOW, THEME beside ENGINE and the unplaced PHRASE
move into the one shared no-effect analysis `directiveNoEffectDiagnostics` (src/mgl/directives.cpp), which compile,
preview (`mgl validate`, the studio editor, MCP validate) and the plan lint already call, so every surface shows the same
warning `mgl.compile.no_effect` with its path, message and hint. An ENGINE track's `FOLLOW HARMONY` whose harmony is
the one its engine sections play (no mode) is realised and reported by nothing. `reportUnrealized` keeps only GENRE.
No note changes. The registry, coverage text, grammar export and its generated JSON name the code; the versioning
record gets a row.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core mgl (arrangement cells, theme_follow) | **Testing**:
new `mgl.compile.no_silent_recorded_only` (mg_core_tests `no_silent_recorded_only_check`), plus the existing mgl
suites (`^mgl\.`, `core.r6_mgl_version_corpus`, the diagnostic census and grammar export checks)
**Constraints**: core Qt-free; compiled notes byte-identical; MGL 1 and grammar revision unchanged (versioning rule 3,
editorial); shared MGL files touched additively (slots 6 and 8 work on MGL too).

## Constitution Check

- II (local, deterministic core): diagnostics only, plain C++ in src/mgl. PASS.
- IV (verified MIDI correctness): notes unchanged, checked by the version corpus and the planted test. PASS.
- V (proportionate verification): one planted test per construct plus the existing suites. PASS.
- Versioning contract: no document becomes invalid (warnings only), so no major version or Known break. PASS.

## Project Structure

```text
src/mgl/directives.cpp            # recorded-only constructs -> mgl.compile.no_effect (shared analysis)
src/mgl/compiler.cpp              # reportUnrealized keeps GENRE only
src/mgl/diagnostic_registry.cpp   # no_effect described as emitted
src/mgl/diagnostic_census.cpp     # the unrealized census plan uses GENRE
src/mgl/coverage.cpp, src/mgl/grammar_export.cpp   # FOLLOW/THEME notes and code lists
docs/mgl/grammar/mgl-1.grammar.json, docs/mgl/grammar.md   # regenerated / one sentence
docs/mgl/grammar/versioning.md    # Recorded behaviour changes row
tests/mgl/no_silent_recorded_only_check.cpp, tests/generators/CMakeLists.txt (registration next to mgl.compile.*)
```

## Complexity Tracking

None.
