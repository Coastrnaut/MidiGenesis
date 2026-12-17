# Implementation Plan: MG-3612 · F05 Independent source review

**Branch**: `speckit/f-catalogue-a` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3612-mg-3612-mgchart-independent-source-review/spec.md`

**Note**: retrospective plan of the review (2026-12-16, audit SHA 99b4c9240) and the follow-up commits 6dd9bbc20
(14 defect fixes with regression cases) and 512ba8ba5 (10 text corrections), gated in batch gate 20261217T051341Z.

## Summary

Two first reviewers each read one slice of the 292 census IDs in source only and wrote one row per ID with evidence,
claim trace, capability fields and a disposition; each slice timed a stratified sample first. A third, independent
reviewer re-read every defect and overstated row plus family samples. The 14 defects were then fixed in the generators
with a regression check, the 10 overstated texts corrected, and the declared-exception list emptied.

## Technical Context

**Language/Version**: review tables (TSV, Markdown) outside the repository; fixes in C++20 (mg_core generators);
regression check in the Qt-free test program `catalog_verify_tool`.

**Primary Dependencies**: MG-3611 census (ID list); generator sources under src/generators at 99b4c9240.

**Storage**: working tables in `C:/GIT/MidiGenesis-tmp/f-programme/F05/` (cited by path and SHA-256); shipped
artefacts in the repository (fixes, regression test, tests/catalog/verification-exceptions.json).

**Testing**: CTest `catalog.f05_defect_regressions` (30 checks); `catalog.f09_matrix` re-checks every fixture
fingerprint, so an output change from a fix would fail it.

**Target Platform**: Windows x64 of record; Linux and macOS CI for the fixes.

**Project Type**: review evidence plus library fixes.

**Performance Goals**: review pace measured, not targeted (0.3-0.5 min per ID in the samples, about 0.1 overall).

**Constraints**: fixes act only on inputs that threw, read out of bounds or produced no notes; fixture bytes unchanged;
Qt-free core.

**Scale/Scope**: 292 IDs, 2 slices (130 + 162), 63 second-review rows, 14 fixes, 10 text corrections.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Check | Result |
|---|---|---|
| II. Deterministic core | Fixes keep byte-identical fixture output; new refusals are typed (generator.register, rhythm.infeasible) | Pass |
| IV/Scope: typed failures | Former throws and out-of-bounds reads become typed refusals | Pass |
| V. Proportionate verification | Source-only review stated as such; regression cases for each fix; one batch gate | Pass |
| VI. No unsupported claims | Overstated catalogue texts corrected to what the code does | Pass |

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/3612-mg-3612-mgchart-independent-source-review/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/review-row.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/generators/catalog.cpp                          register guards, tintinnabuli triad, corrected texts
src/generators/engines/stochastic_phrases.cpp       sp_weighted_grammar range edge
src/generators/rhythm_grammar.cpp                   1/x and 2/x refusals
src/generators/textures/accompaniment_textures.cpp  at_* high-zone tones
src/generators/textures/arpeggio_extensions.cpp     ax_register_exchange one-pitch-class chords
src/generators/{melody_search,narrative_energy,phrase_architecture,voice_leading}.cpp   corrected texts
tests/tools/catalog_verify_tool.cpp                 `defects` command
tests/catalog/CMakeLists.txt                        catalog.f05_defect_regressions
tests/catalog/verification-exceptions.json          declared exceptions (now empty)

C:/GIT/MidiGenesis-tmp/f-programme/F05/  (outside git)
├── review_slice_A.tsv, review_slice_B.tsv, second_review.tsv
├── slice_A_ids.txt, slice_B_ids.txt, slice_A_timing.md, slice_B_timing.md
└── F05-summary.md
```

**Structure Decision**: review evidence stays outside git as working tables; only fixes and tests ship.

## Complexity Tracking

No violations.
