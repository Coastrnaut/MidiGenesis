# Implementation Plan: GENRE in MGL changes generation

**Branch**: `feat/mg-3743-3763-genre-gen` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

Before the compile stages run, a plan that states GENRE is copied and each open track (no ENGINE, THEME or IN material;
no INSTRUMENT or PROGRAM) whose role the preset has takes the preset's engine and instrument for that role. Each fill is
a `mgl.compile.genre_default` note. Plans without GENRE never take the new path, so their bytes and diagnostics stay
identical.

## Technical Context

**Language/Version**: C++20, CMake presets
**Primary Dependencies**: mg_core (src/mgl, src/generators); Qt-free
**Testing**: new `core.mgl_genre_defaults_mg3763` (planted plans: funk fill, PROGRAM 38 kept, ENGINE kept, KEYS
untouched, nothing filled keeps the unrealized note, no-GENRE bytes against a recorded hash, unknown genre refused);
updated `cli.mgl_genre` (MG-1396: GENRE no longer changes "no byte" when a track is open; the notes are compared
instead), `cli.mgl_coverage_drift` and `cli.mgl_examples_drift` regenerated, diagnostic census entry
**Target Platform**: Windows x64 of record; Linux, macOS development
**Project Type**: library + CLI (the MCP and studio compile paths share the compiler)
**Constraints**: no-GENRE plans byte-identical; nothing the plan states is overridden
**Scale/Scope**: compiler.cpp, coverage.cpp, examples.cpp, diagnostic registry and census, one new test, two updated

## Constitution Check

- I C++/CMake: PASS. II Qt-free deterministic core (pure function of the document): PASS. III registered engines and
  catalogued instruments only: PASS. IV MIDI correctness: no-GENRE bytes pinned: PASS. V own and touched tests: PASS.
  VI the note tells exactly what was filled; no quality claim: PASS. VII no new data: PASS.

## Project Structure

```text
src/mgl/compiler.cpp           applyGenreDefaults(doc) -> filled copy + notes; compile uses the copy
src/mgl/diagnostic_registry.cpp mgl.compile.genre_default (note, seeded by the census)
src/mgl/diagnostic_census.cpp  seed plan for the new code (if the census needs one)
src/mgl/coverage.cpp, src/mgl/examples.cpp   GENRE wording
tests/core_standalone/mgl_genre_defaults_check.cpp (new); tests/cli/mgl_genre.cmake (updated)
tests/resources/generated/reference/mgl/{coverage-matrix.md,model-reference.md} regenerated
```

## Design

1. `applyGenreDefaults`: when `doc.genre` names a profile (semantic validation already refused unknown ids), copy the
   document; for each track compute its role (ROLE, else INSTRUMENT's role); find the preset's first RoleSpec with that
   role; if the track is open for material, set `engine = spec.strategy`; if it states no INSTRUMENT and no PROGRAM and
   `spec.instrument` is not empty, set `instrument = spec.instrument`. Record a note per fill (path `/tracks/i/engine`
   or `/tracks/i/instrument`, located at the track's name token).
2. compileImpl runs on the filled copy; the unrealized GENRE note is written only when nothing was filled.
3. The source map keeps the track AST paths (the fields are new, the tracks are the same).

## Complexity Tracking

None.
