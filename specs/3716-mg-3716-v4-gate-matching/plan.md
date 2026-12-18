# Implementation Plan: v4 edit gates match onsets by lane and count notes in the parent's sections

**Branch**: `feat/mg-3716-3718-v4-gates` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3716-mg-3716-v4-gate-matching/spec.md`

## Summary

Two edit gates of MG-3715 (`target check` and `editGates`) refused ordinary v4 edits in Music's pilot. The onset_shift
gate pairs a lane's left-over notes by onset within the tolerance (same pitch first, then any pitch) before it looks for
same-pitch moves, and the note-count guard counts both songs against the parent's sections in the parent's ticks, with a
window of half the onset tolerance before each section start for humanized attacks. The 15 percent band itself is
unchanged and applied literally.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: mg_core only (analysis, mgl chart builder); no Qt

**Storage**: N/A (reads chart or MIDI bytes; reports go where `target check --out` writes them, unchanged)

**Testing**: CTest `analysis.fault_gate_matching` (mg_core_tests `v4_target_check gate_matching DIR`); the existing
`analysis.fault_*` and `cli.fault_check` tests as regression guards

**Target Platform**: Windows x64 of record; Linux and macOS development platforms

**Project Type**: library + CLI

**Performance Goals**: the pairing is quadratic per lane over left-over notes only (a few hundred at most); a check
stays well under a second per pair

**Constraints**: Qt-free core; deterministic, byte-identical reports; rules file format and report schema unchanged

**Scale/Scope**: one source file, one test file, one CMake line, four fixtures

## Constitution Check

- I. Native toolchains: C++ and CMake only. Pass.
- II. Local-first, deterministic core: no I/O or network added; the pairing order is fixed (onset, pitch, index). Pass.
- III. Modular engines: change stays inside `mg::analysis::target`. Pass.
- IV. Verified MIDI correctness: fixtures built by the real chart builder reproduce the pilot's humanizer jitter. Pass.
- V. Proportionate verification: targeted test plus the existing gate tests; v1 rescoring shows scores unchanged. Pass.
- VI. Honest quality claims: the gates guard edits; nothing here changes the graded CHART. Pass.
- VII. Provenance and license: fixtures are original synthetic charts written for the tests. Pass.

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/3716-mg-3716-v4-gate-matching/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/edit-gates.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/analysis/v4_target.cpp                     # noteDiff onset pairing; parentRows note_count spans
tests/analysis/v4_target_check.cpp             # case gate_matching
tests/analysis/CMakeLists.txt                  # analysis.fault_gate_matching
tests/fixtures/target/gate-matching/           # v1, repitch, add, thin (.mgchart, LF bytes via .gitattributes)
```

**Structure Decision**: existing single-project layout; no new files in src/ or include/.

## Complexity Tracking

None.
