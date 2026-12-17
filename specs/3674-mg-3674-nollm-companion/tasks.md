# Tasks: No-LLM conformance companion (MG-3674)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/nollm.md

## Phase 1: Setup

- [X] T001 Declare the catalogue, generateFixtures, runFixtures and the forbidden-key list in include/midigenesis/mgl/nollm.h
- [X] T002 Add src/mgl/nollm.cpp to mg_core and src/cli/nollm_cli.cpp to midigenesis in src/CMakeLists.txt

## Phase 2: Foundational

- [X] T003 Write the directive catalogue (header, pattern, section and take families; dialects; min and max version) and the generator description text, and take generatorSha256 over that text, in src/mgl/nollm.cpp

## Phase 3: User Story 1, generate the fixture set (P1)

- [X] T004 [US1] Implement the chart writer in src/mgl/nollm.cpp. It covers:
  - the pair rotation (k-1) mod 6;
  - chart seed = splitmix64(seed + k);
  - every listed directive with rotating min, max or middle boundary values;
  - on alternate rounds (((k-1) div 6) odd), every off-catalogue directive, marked in_place false;
  - empty TAKE, same-pitch overlap, order clause and preserve edge;
  - "Fixture NNNN" titles;
  - LF endings and END OF SONG.
- [X] T005 [US1] Implement 0-5 seeded edit plans per chart (repitch, add, remove, replace, empty) and the
  `mg.nollm.fixtures/1` manifest in src/mgl/nollm.cpp. The manifest has no expected effects, and seeds are decimal
  strings.
- [X] T006 [US1] Implement `nollm generate` in src/cli/nollm_cli.cpp and the dispatch in src/cli/main.cpp:
  - refusals nollm.count, nollm.out_repo and nollm.out_not_empty (exit 5);
  - usage errors exit 2;
  - the final line `generated N charts sha256 H`.
- [X] T007 [US1] Add core.nollm generator checks in tests/core/test_nollm.cpp:
  - byte reproducibility;
  - a different seed differs;
  - a 12-chart set covers the whole catalogue and all six pairs;
  - pinned manifest sha for dev seed 7, count 12;
  - charts are titled Fixture NNNN.

## Phase 4: User Story 2, record what the product does (P1)

- [X] T008 [US2] Implement runFixtures in src/mgl/nollm.cpp:
  - the checkJson verbatim;
  - the compileChart code, or the SMF sha256 and bytes;
  - each edit through extract (preserve), the plan, then write, using the note-index rule;
  - "no product report" for stages that did not run;
  - the outcome hash recorded, and the export bytes returned by file name.
- [X] T009 [US2] Implement `nollm run` in src/cli/nollm_cli.cpp:
  - refusals nollm.outcomes_hash, nollm.manifest and nollm.fixture_digest, plus the out-folder guards, all before
    anything is written;
  - writes run.json, midi/ and edits/;
  - the final line `ran N charts sha256 H`.
- [X] T010 [US2] Add core.nollm runner checks in tests/core/test_nollm.cpp:
  - one row per chart, in order;
  - every stage is a product object or "no product report";
  - a planted reader-refused chart still gets a row;
  - the outcome hash is recorded;
  - the run is deterministic.

## Phase 5: User Story 3, no outcomes in engineering code (P1)

- [X] T011 [US3] Add a forbidden-key scan, at any depth, over the manifest and run.json in tests/core/test_nollm.cpp

## Phase 6: Polish

- [X] T012 Add the CLI test tests/cli/nollm.cmake (cli.nollm) and register it in tests/cli/CMakeLists.txt. It covers:
  - generate twice and compare the bytes;
  - the run gate with a missing or bad hash;
  - a tamper refusal;
  - out_not_empty;
  - out_repo;
  - count 0.
- [X] T013 Register core.nollm in tests/core/CMakeLists.txt, and add a `nollm` section to docs/cli/README.md
- [X] T014 Build, then run the core.nollm, cli.nollm and cli.usage_exit_code tests and the touched mgl and chart tests

## Dependencies

T001-T003 → US1 (T004-T007) → US2 (T008-T010) → US3 (T011) → Polish. US3 needs the outputs of US1 and US2.

## Phase 7: Amendment 001 (TAKE-bounds class, research ruling 2026-12-17)

- [ ] T015 [US1] Add generateTakeBounds and takeBoundsDescription in include/midigenesis/mgl/nollm.h and src/mgl/nollm.cpp. They write 29 fixed cases, with the class flag and case on each entry and the generator sha over both descriptions (FR-A1..A3, A5).
- [ ] T016 [US1] Add `--class mixed|take-bounds` to `nollm generate` in src/cli/nollm_cli.cpp. An unknown class exits 2 (FR-A1).
- [ ] T017 [US2] Extend tests/core/test_nollm.cpp and tests/cli/nollm.cmake:
  - default pin unchanged;
  - 29 cases, byte-reproducible;
  - class flags;
  - one run row per case, no forbidden key (FR-A4).
- [ ] T018 Update docs/cli/README.md, then build and run core.nollm and cli.nollm.
