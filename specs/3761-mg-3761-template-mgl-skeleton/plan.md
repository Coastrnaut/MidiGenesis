# Implementation Plan: arrangement template writes an MGL skeleton

**Branch**: `feat/mg-3756-3761-mgl-arrange` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

A core function builds a Document from an arrangement template (sections, energies, role tracks with SECTIONS lists, one harmony stub) and returns canonical text through the formatter. `mgl scaffold` prints or writes it.

## Technical Context

**Language/Version**: C++20, CMake presets
**Primary Dependencies**: mg_core (src/mgl, src/generators); Qt-free, no I/O in core
**Testing**: CTest `core.mgl_arrange_group` subcases (planted plans in the test source) and `cli.mgl_*` cases
**Target Platform**: Windows x64 of record; Linux, macOS development
**Project Type**: library + CLI
**Constraints**: the text is canonical (`mgl format --check` accepts it); the catalog is not changed
**Scale/Scope**: a few source files, one test file

## Constitution Check

- I C++/CMake only: PASS. II Qt-free deterministic core: PASS (core code in src/mgl, no Qt, no I/O; same seed, same
  bytes). III modular, opt-in: PASS. IV MIDI correctness: compiled songs still pass the score validator: PASS.
  V own tests only (feature regexes, cli mgl suite): PASS. VI no quality claim; contrast and endings are described, not
  scored: PASS. VII planted fixtures only, no copied music: PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

```text
include/midigenesis/mgl/scaffold.h   ScaffoldOptions, scaffoldText()
src/mgl/scaffold.cpp                  template -> Document
src/cli/mgl_cli.cpp                   mgl scaffold
tests/core_standalone/mgl_arrange_group_check.cpp, tests/mgl/CMakeLists.txt
```

## Design

1. Document: title = template name; KEY from option (default C major), parsed as the KEY statement; TEMPO = template
   tempo; METER num/den; sections: label upper-cased, bars, TYPE = template type (lower case word), ENERGY.
2. HARMONY main { I | IV | V | I }.
3. Roles: union over sections in letter order D B K C P S A G L W R X; historical templates (no roles) use D B K L.
   Track name = role name upper-cased; ENGINE = fallbackChain(role)[0]; ROLE; SECTIONS = sections that list the role,
   omitted when all do.
4. CLI: --template (required), --key, --out. Unknown id: exit 2 listing ids. Bad key: exit 2.

## Evidence

- `mgl.arrange.scaffold_all_validate` (AC-1, SC-001): every catalog template; validate and format check.
- `mgl.arrange.scaffold_compiles_in_order` (AC-2, SC-002): song_verse_chorus_short sections and bars; drums not in OUTRO.
- `cli.mgl_scaffold_stdout`, `cli.mgl_scaffold_unknown` (FR-004).
- Determinism: the text depends only on the template and key (no seed, time or path); the test writes it twice and compares.

## Complexity Tracking

None.
