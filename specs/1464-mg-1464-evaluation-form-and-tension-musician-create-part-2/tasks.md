# Tasks: MG-1464 sonata sections from the af_sonata engine

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/sonata-plan.md](contracts/sonata-plan.md)

## Phase 1: Setup

- [x] T001 Declare `SonataSpan`, `isSonataForm`, `sonataRole` and `sonataFormNotes` with comments in include/midigenesis/generators/algorithmic_form.h

## Phase 2: User Story 1 - A sonata song whose line follows the sonata plan (P1)

Goal: one theme pair, each section playing its role. Independent test: `core.engine.sonata_sections`.

- [x] T002 [US1] Implement `isSonataForm` (labels theme1, theme2, development, recap_theme1, recap_theme2 all present) and `sonataRole` (unknown label: "development") in src/generators/engines/algorithmic_form.cpp
- [x] T003 [US1] Implement `sonataFormNotes`: engine limits ("bars >= 5, span >= 12, >= 8 scale pitches, <= 8192 half-beat steps"), bar sum check (`form.infeasible`), theme pair from the stream, every role of spec FR-002 including the exposition_repeat split (largest remainder, exposition proportions), in src/generators/engines/algorithmic_form.cpp
- [x] T004 [US1] In composeSong, for a part with engine `af_sonata` and a sonata form, realise the plan once from `<track>#sonata` and take each section's notes from it; report note; refused plan → per-section route with a report note naming the code, in src/generators/song.cpp
- [x] T005 [US1] Write tests/core_standalone/sonata_sections_check.cpp: plan over the classical_sonata_allegro sections (C major, register 60..84) checking theme1 = recap_theme1, theme2 = recap_theme2 + 4 steps with equal rhythm, transition from home to +4, development not a theme restatement, coda ends at home, exposition_repeat = exposition when lengths match, isSonataForm on the catalog; a composed song (template, Strings role with af_sonata) carrying the report note and equal rhythm in theme2/recap_theme2
- [x] T006 [US1] Register `core.engine.sonata_sections` in tests/generators/CMakeLists.txt (mg_core_tests, PASS_REGULAR_EXPRESSION "sonata_sections_check: OK", TIMEOUT 300)

## Phase 3: Polish

- [x] T007 Build through the build token; run `core.engine.sonata_sections` and the existing algorithmic-form and arrangement tests (`-R "sonata|algorithmic_form|arrangement"`)

## Dependencies

T001 → T002, T003 → T004; T005/T006 after T001. Single story.

## Converge (2026-12-18)

Assessed the code against spec, plan, contracts and tasks after the Release build of feat/w1-g014-evaluation: every FR
and task is built and its tests pass (`ctest --tests-from-file`, 10/10 group tests passed). No remaining work appended.
