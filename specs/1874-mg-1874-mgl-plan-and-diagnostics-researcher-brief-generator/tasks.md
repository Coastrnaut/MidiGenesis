# Tasks: Seeded brief generation and automatic grammar validation (MG-1874)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/brief-commands.md

## Phase 1: Setup

- [X] T001 Add RESUME.md to specs/1874-mg-1874-mgl-plan-and-diagnostics-researcher-brief-generator/ and list `brief_grammar.cpp` in tools/evidence/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Grammar v3 constant table (F3 block, plans P1-P4 with section bars, lists tempo 9, tonic 12, mode 2, character 12, required roles `drums, bass, piano, lead`, sha256 `6ae567c4…feafb`) and the seed rule `choiceIndex(seed, k, c)` in tools/evidence/brief_grammar.cpp

## Phase 3: User Story 1 - generate (P1)

**Independent test**: zero seed, k = 1 gives P1, 112, B minor, dark with the test vector digests.

- [X] T003 [US1] `brief generate --seed --k --grammar-sha256 [--out]` writing mg.brief.generate/1 and the field text (LF), refusing evidence.brief.grammar_unknown / evidence.brief.seed / evidence.brief.k with exit 7, in tools/evidence/brief_grammar.cpp; register it in tools/evidence/commands.cpp

## Phase 4: User Story 2 - check (P1)

**Independent test**: valid brief passes; one planted brief per rule V1-V8 fails with that id.

- [X] T004 [US2] `brief check --brief [--seed --k]` applying V1-V8 (V7 not applicable without seed), listing V9, copying and artist_imitation as reading checks not run, in tools/evidence/brief_grammar.cpp

## Phase 5: Polish

- [X] T005 tests/evidence/brief/brief_grammar.cmake (test vector, determinism, refusals, valid pass, eight planted defects, CR line ends) registered as evidence.brief_grammar in tests/evidence/CMakeLists.txt; regenerate the interface index if it lists the new commands
- [ ] T006 Build mg_evidence, run `^evidence\.brief_grammar$` and the interface index and honesty checks, write evidence/run.md, delete RESUME.md

## Dependencies

T001 -> T002 -> T003, T004 (same file, sequential) -> T005 -> T006.
