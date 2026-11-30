# Implementation Plan: MG-164 MGL coverage

**Branch**: `worktree-agent-aa9a42e42997b4240` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add a Qt-free construct catalog (`include/midigenesis/mgl/coverage.h`, `src/mgl/coverage.cpp`) with id, kind, canonical
JSON identity, text form, semantics, realization (compiled / validated / recorded), introducing feature and aliases for every
MGL 1 construct, a generated Markdown matrix (CLI `mgl coverage`, checked-in docs/mgl/coverage-matrix.md, drift-checked), and
a conformance suite with one case per id. Make two declared-but-unusable constructs useful without changing historical
results: engine-less tracks may play phrases (semantic, compiler, preview, transaction re-tiling), and track/override DENSITY
thins engine-cell notes deterministically.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: mg_core MGL modules (semantic.cpp, compiler.cpp, preview.cpp, transaction.cpp, motif resolution),
MG-163 schema (coverage cross-check), MG-162 completion (phrase names offered after a track's THEME)

**Storage**: docs/mgl/coverage-matrix.md (generated); docs/mgl/model-reference.md regenerated (pinned hash updated)

**Testing**: QtTest tests/unit/test_mgl_coverage.cpp (catalog invariants, schema cross-check, conformance per id, phrase
tracks, density), existing suites unchanged except: test_mgl_editor_support expectation for track THEME completion (phrases now
offered); CTest cli.mgl_coverage_out/_drift; MG-164 step in mgl_check.

**Target Platform**: Windows x64 Debug/Release/core-only

**Project Type**: library + CLI

**Performance Goals**: conformance suite < 30 s Debug

**Constraints**: historical compile oracles (tests/fixtures/mgl/compile/oracle.json, transaction fixtures) unchanged; no
syntax change; schema hash unchanged

**Scale/Scope**: 1 new core module, edits in 4 core sources, CLI, docs, 1 test suite

## Constitution Check

I PASS; II deterministic (density selection seed-independent, phrase tiling exact) PASS; III no new dependency PASS; IV score
validity unchanged (compiled scores still pass validateComposition) PASS; V test-first PASS; VI honest classification of
recorded constructs (not counted) PASS; VII original material PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/mgl/coverage.h   # NEW: ConstructKind, Realization, ConstructInfo, constructCatalog(), findConstruct(), coverageMatrix()
src/mgl/coverage.cpp                 # NEW
src/mgl/semantic.cpp                 # track THEME may name a phrase
src/mgl/compiler.cpp                 # phrase tiling; DENSITY thinning; unrealized notes updated
src/mgl/preview.cpp                  # phrase notes counted like theme notes
src/mgl/transaction.cpp              # replace_motif re-tiles phrase tracks that use the theme
src/mgl/editor.cpp                   # completion after track THEME offers phrases
src/mgl/examples.cpp, include/.../examples.h  # reference text + pinned hash
src/cli/mgl_cli.cpp                  # `mgl coverage [--out FILE]`
docs/mgl/coverage-matrix.md, docs/mgl/model-reference.md
tests/unit/test_mgl_coverage.cpp     # NEW
tests/unit/test_mgl_editor_support.cpp  # expectation update (phrase names)
tests/CMakeLists.txt, tests/core_standalone/mgl_check.cpp
specs/147-.../contracts/mgl-ast-v1.md # §9.13
```

## Complexity Tracking

No violations. DENSITY realization changes compiled output for plans that set DENSITY (documented behaviour change; no
historical oracle pins such output).
