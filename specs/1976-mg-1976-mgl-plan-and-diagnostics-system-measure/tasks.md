# Tasks: engine limits in the song's own context, linted before compile (MG-1976)

**Input**: specs/1976-mg-1976-mgl-plan-and-diagnostics-system-measure/ (plan.md, spec.md, research.md, data-model.md, contracts/lint-cause.md)

**Tests**: requested by the ledger acceptance.

**Feature CTest regex**: `^(mgl\.lint_engine_limits_in_context|core\.mgl_lint(_engine_preconditions)?|cli\.mgl_lint_engine_cells|core\.r6_mgl_version_corpus)$`;
touched areas: MGL, CLI and MCP suites (src/mgl changes reach CLI `--lint` and MCP `mgl.lint`), and
`ctest --preset agent-ninja-product` (tests/ and CMake change).

**Planted faults** (run once each, record the failing case in research.md, revert):
- F1: `classifyRefusals` ignored (cause always "other") → cases section_length and chords fail.
- F2: the chords run reuses the cell's own chords → case chords reports "other" and fails.
- F3: `classifyRefusals` defaults to true → case default_unchanged fails (it counts engine runs of a default compile and compares the song hash with the option off).

## Phase 1: Setup

- [ ] T001 Pick the planted engines on the catalogue (section length: an engine with song-situation minBars ≥ 2 from tests/resources/generated/reference/catalog/engine-limits.md; chords: a harmony-dependent engine that refuses a chosen harmony but succeeds on the fixture chords) and record ids and refusal codes in specs/1976-mg-1976-mgl-plan-and-diagnostics-system-measure/research.md
- [ ] T002 [P] Create tests/fixtures/mgl/mg1976/short_section.mgl, fixed_section.mgl, hostile_chords.mgl and fixed_chords.mgl from T001's choices

## Phase 2: Foundational

- [ ] T003 Add `bool classifyRefusals = false;` to `CompileOptions` and `std::string cause; int neededBars = 0;` to `FamilyFallback` in include/midigenesis/mgl/compiler.h ("cause: section_length | chords | other | empty when classification off")
- [ ] T004 In src/mgl/compiler.cpp, where a refusing cell is recorded in `familyCounts.fallbacks`, when `classifyRefusals`: when the cell's bars are below `gen::kLimitProbeMaxBars`, run the refusing engine on a copy of the cell's `StrategyInput` with `bars = gen::kLimitProbeMaxBars` → ok means candidate `section_length` (confirmed in T006 against the measured minimum; otherwise it falls through to the chords run); and in every case also on a copy whose chords are those of `gen::limitProbeInput(info, gen::LimitSituation::Song)` with the cell's bars, recording whether it succeeds (`chords` when it does and the cell is not section_length; else `other`); both runs use the cell's seed and are discarded
- [ ] T005 [P] Add `std::string cause;` to `LintFinding` in include/midigenesis/mgl/lint.h and emit `"cause"` in `lintReportJson` (src/mgl/lint.cpp) only when non-empty

## Phase 3: User Story 1 - Section too short (P1) MVP

**Independent test**: `mgl.lint_engine_limits_in_context` case section_length

- [ ] T006 [US1] In the engineCells block of src/mgl/lint.cpp set `co.classifyRefusals = true`; for a candidate `section_length` look up `gen::measureEngineLimits(reg, info, gen::LimitSituation::Song).minBars` (cached per engine for this lint call); keep `section_length` only when the section's bars are below that minimum (FR-002), else re-classify the cell with the chords run result recorded by T004; word the finding "section '<s>' is <b> bar(s); engine <e> needs at least <n> bars in a song" with hint "lengthen the section to <n> bars or choose another engine"; set `cause`
- [ ] T007 [US1] Create tests/mgl/lint_engine_limits_context_check.cpp case section_length (short_section: one finding, cause section_length, both numbers; fixed_section: none) and register `mgl.lint_engine_limits_in_context` in tests/mgl/CMakeLists.txt (TIMEOUT 300) with its honesty entry in tests/r6/end_user_paths/honesty-reasons.json

## Phase 4: User Story 2 - Chords (P1)

**Independent test**: case chords

- [ ] T008 [US2] In src/mgl/lint.cpp word `chords` findings "engine <e> refuses the chords of section '<s>' ([code])" with hint "change the section's harmony or choose an engine that follows any chords"; `other` keeps today's text
- [ ] T009 [US2] Case chords in tests/mgl/lint_engine_limits_context_check.cpp (hostile_chords: one finding, cause chords; fixed_chords: none)

## Phase 5: Polish

- [ ] T010 Case default_unchanged: `lintPlan` with default options gives the same findings as before on all mg1976 fixtures; a default `compile` of short_section.mgl runs no classification (engine run counter via a counting registry wrapper) and its song hash equals the hash with the option explicitly off
- [ ] T011 Case timing: lint with engine cells on the four fixtures stays within 2 s of the same lint with `classifyRefusals` forced off
- [ ] T012 Update tests that pin `lint.engine.precondition` JSON (core.mgl_lint_engine_preconditions, cli.mgl_lint_engine_cells) only where they compare whole objects, adding the `cause` key
- [ ] T013 Run core.r6_mgl_version_corpus (lint error counts unchanged, SC-002) and planted faults F1-F3; record and revert
- [ ] T014 Run the feature regex and touched-area tests through the test token

## Dependencies

T001-T005 first (T002 and T005 parallel); US1 before US2 (same lint block); Phase 5 last.

## Implementation strategy

US1 (section length) is the MVP; US2 adds chords using the same classification.
