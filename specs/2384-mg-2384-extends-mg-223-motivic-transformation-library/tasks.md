# Tasks: Masking, inversion, retrograde and melodic builder aliases (MG-2384)

**Input**: Design documents from `specs/2384-mg-2384-extends-mg-223-motivic-transformation-library/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/motif-mask-invert-retrograde-aliases.md

**Tests**: requested by the spec (FR-009: `backlog.r8_111.ac01`, `backlog.r8_111.ac02`).

## Phase 1: Setup

- [X] T001 Register the test program `mg2384_motif_aliases` (mg_core_tests, tests/core_standalone/mg2384_motif_aliases.cpp) and the tests `backlog.r8_111.ac01` / `backlog.r8_111.ac02` (PASS_REGULAR_EXPRESSION "mg2384_motif_aliases acNN: OK") in tests/generators/CMakeLists.txt
- [X] T002 Add the two sorted rows `backlog.r8_111.ac01` / `backlog.r8_111.ac02` to tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: Foundational

(none: both stories build on MG-223's Figure and lock guard, which exist)

## Phase 3: User Story 1 - mask, invert and reverse a motif (P1)

**Goal**: FR-001..FR-005. **Independent Test**: case ac02.

- [X] T003 [US1] Declare `maskFigure(f, keep)`, `invertFigure(f, axisDegree)` ("axis -64..64") and `retrogradeFigure(f)` in include/midigenesis/generators/motif_transforms.h, not listed in `transformCatalog()`
- [X] T004 [US1] Implement them in src/generators/motif_transforms.cpp: validate first (`motif.invalid`); mask "wrong size -> motif.bad_param; no true -> motif.invalid; false on a locked note -> motif.locked" (through the lock guard); inversion d -> 2a - d for unlocked notes; retrograde onset' = span - onset - duration, re-sorted, through the lock guard
- [X] T005 [US1] Case ac02 in tests/core_standalone/mg2384_motif_aliases.cpp: the three reference results; 50-seed identities (invert twice, reverse twice, keep-all mask); locked third note (inversion keeps degree 1, retrograde and dropping it give `motif.locked`); refusals (size, empty mask, axis 65, invalid figure); a symmetric locked note reversed without failure

## Phase 4: User Story 2 - name a melodic builder in plain words (P2)

**Goal**: FR-006, FR-007. **Independent Test**: case ac01.

- [X] T006 [P] [US2] Declare `BuilderAlias`, `builderAliases()`, `ResolvedBuilder`, `resolveBuilder(word)` in include/midigenesis/generators/builder_aliases.h
- [X] T007 [US2] Implement the table (6 contour, 3 phrase pairs, 8 phrase forms; families `contour`, `call_response`, `phrase_form`) and the lookup (lower-case, spaces/hyphens/underscores dropped; a catalogue id resolves to itself; else `motif.unknown_builder`) in src/generators/builder_aliases.cpp
- [X] T008 [US2] Case ac01 in tests/core_standalone/mg2384_motif_aliases.cpp: each alias's strategy is in `GeneratorRegistry::builtin()`; 17 of 17 builders aliased; no duplicate normalised alias; sample words in mixed case and hyphens resolve; an unknown word fails

## Phase 5: Polish

- [X] T009 Build mg_core_tests; run `^backlog\.r8_111\.`, the MG-223 test and the catalogue fixture test (unchanged)
- [X] T010 Planted faults: (a) one alias pointing at `contour_spiral` (not registered) fails ac01; (b) retrograde without the lock guard fails ac02; record both here

## Dependencies

T001-T002 first; US1 (T003-T005) and US2 (T006-T008) touch different source files and can run in either order; they share the test file, so T005 and T008 run in order; T009-T010 last.

## Parallel opportunities

T006 (new header) can run beside T003-T004.

## Implementation strategy

MVP is US1 (AC-2); US2 closes AC-1.

## Implementation notes (speckit-implement, 2026-12-22)

- T001-T008 done. The alias table has 31 aliases over the 17 builders; "period" alone was left out (it would be
  ambiguous between the contrasting period and the antecedent-consequent pair).
- T009: `backlog.r8_111.ac01`, `backlog.r8_111.ac02`, `test_motif_transforms` and `test_catalog` passed (catalogue and
  fixtures unchanged; `transformCatalog()` still has 12 entries).
- T010 planted faults: (g) alias `wave` pointed at `contour_spiral`: ac01 failed ("not registered"); (h) retrograde
  without the lock guard: ac02 failed at the locked-note refusal. Both reverted.
