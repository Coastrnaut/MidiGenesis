# Implementation Plan: Plan directive realization (MG-637)

**Branch**: `feat/mg-637-directives` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/637-mg-637-plan-directive-realization/spec.md`

## Summary

Realize three recorded MGL directives in the compiler and turn the other two into explicit warnings (research EP-16):
ENERGY a TO b becomes a velocity ramp over the section; VARIATION moves a seed-deterministic share of engine notes to
neighbouring chord tones (drums: velocity spread); DEVELOPMENT develops every second statement of a tiled theme.
VOICING and CADENCE produce `mgl.compile.no_effect` warnings. One Qt-free module (`src/mgl/directives.cpp`) holds the
realizations and the no-effect analysis; compile, preview (validate, studio editor, MCP validate) and the MG-619 lint
call it, so all surfaces agree.

## Technical Context

**Language/Version**: C++20, MSVC (VS 2022 CI / local), CMake presets

**Primary Dependencies**: mg_core only (score, theory scales, RandomStream, mgl arrangement/motif/timeline); Qt 6 only in existing GUI/tests

**Storage**: N/A (derived; nothing persisted, no schema or `.mgproj` change)

**Testing**: Qt-free `core.mgl_directives` (mg_core_tests, every preset incl. core-only), QtTest updates (test_mgl_coverage, test_mgl_compiler, test_mgl_corpus, test_mgl_lint, GUI editor), Python generated-doc checkers

**Target Platform**: Windows x64

**Project Type**: desktop app + CLI + MCP over a Qt-free core library

**Performance Goals**: one extra linear pass per affected cell; no measurable change for plans without the directives

**Constraints**: deterministic per seed; byte-identical output for plans not using ENERGY TO / VARIATION / DEVELOPMENT; no network

**Scale/Scope**: ~1 new core module (~300 lines), compiler/preview/lint hooks, coverage catalogue, model reference text + pin, docs regeneration

## Constitution Check

- I Native toolchain: C++20/MSVC/CMake only. PASS
- II Local-first deterministic core: logic in mg_core, seeded substreams `mgl/<track>/<section>/variation`; no I/O, no network. PASS
- III Modular engines: engines untouched; realization is a post-pass in the MGL compiler. PASS
- IV MIDI correctness: velocities clamped 1..127, pitches 0..127 (fold by octaves), notes stay inside the section. PASS
- V Test-first: red-phase log before implementation (`.autonomy/evidence/MG-637/red.log`). PASS
- VI Honest quality: no listening claims; changed hashes listed; no-effect cases warned rather than hidden. PASS
- VII Provenance/privacy: no copied music; examples are original. PASS
- Studio 2.0 durability: plan edits still go through the workspace; this feature only changes derived compile output. PASS

Post-design re-check: PASS (no new persistence, no new controls, no network).

## Project Structure

### Documentation (this feature)

```text
specs/637-mg-637-plan-directive-realization/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/directives.md
├── checklists/requirements.md, checklists/directives.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/mgl/directives.h      # new: realizations + no-effect analysis (contract)
src/mgl/directives.cpp                    # new
src/mgl/compiler.cpp                      # call ramp/variation/development; drop the five unrealized notes; add warnings
src/mgl/preview.cpp                       # append directiveNoEffectDiagnostics (validate, editor, MCP validate)
src/mgl/lint.cpp, include/.../lint.h      # rule lint.directive.no_effect
src/mgl/coverage.cpp                      # realization status changes
src/mgl/examples.cpp, include/.../examples.h  # reference text + SHA-256 pin
src/CMakeLists.txt (mg_core source list)
tests/core_standalone/mgl_directives_check.cpp + tests/CMakeLists.txt
tests/unit/test_mgl_coverage.cpp, test_mgl_compiler.cpp, test_mgl_corpus.cpp, test_mgl_lint*.cpp, GUI editor test
docs/mgl/* (regenerated), MCP interop goldens (regenerated if changed)
```

**Structure Decision**: new module beside theme_follow (MG-620 precedent: one implementation shared by compiler, preview and lint).

## Design

### Interfaces (see contracts/directives.md)

- `void applyEnergyRamp(std::vector<Note>&, Tick s0, Tick s1, double e0, double e1)`
- `void applyVariation(std::vector<Note>&, double amount, bool percussive, const std::vector<ChordEvent>&, const KeySignature&, int low, int high, RandomStream)`
- `std::vector<ThemeItem> developStatement(const std::vector<ThemeItem>&, std::string_view development, int statement, const KeySignature&)`
- `std::vector<Diagnostic> directiveNoEffectDiagnostics(const Document&, const Arrangement&, const MotifResolution&, const MusicalTimeline&)`

### Compile order per cell (unchanged before the marked steps)

engine run (+fallback) -> clip to section -> DENSITY thinning -> **VARIATION (engine cells)**; theme tiling with **DEVELOPMENT per statement** -> FOLLOW HARMONY -> **ENERGY ramp (all cells)** -> id allocation / base merge (locked base material untouched).

### Thread / transaction boundaries

Compile is a pure function on the caller's thread; the workspace commits its result through the existing durable path. No new threads, no shared state.

### Migration

None: no grammar, schema, AST JSON or project format change. Score changes only for plans using the realized directives (recorded in evidence).

### Oracle / fixtures

- Per-directive with/without compiles (coverage conformance: compiled constructs must change the score, recorded ones must not and must warn).
- Exact oracles in `core.mgl_directives`: ramp velocities at known ticks; development pitch/duration sequences for each value; variation determinism (same seed equal, register respected, moved notes are chord tones, count = round(0.5 v n)).
- Hash table of corpus, examples and compile fixtures before (main build) and after.

### Negative / security / accessibility tests

- Negative: ENERGY a TO a, VARIATION 0, VARIATION on theme cell / muted IN, DEVELOPMENT NONE / unplaced / single statement each warn; locked base notes unchanged with `--base`.
- Security: no new inputs beyond parsed plans; diagnostics bounded/sanitized by existing MG-166 path.
- Accessibility: the warning is a row in the existing keyboard-navigable `mglDiagnostics` list; GUI test checks the row and caret activation.
