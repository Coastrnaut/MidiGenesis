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

- [X] T001 Pick the planted engines on the catalogue (section length: an engine with song-situation minBars ≥ 2 from tests/resources/generated/reference/catalog/engine-limits.md; chords: a harmony-dependent engine that refuses a chosen harmony but succeeds on the fixture chords) and record ids and refusal codes in specs/1976-mg-1976-mgl-plan-and-diagnostics-system-measure/research.md (reader tick01, 2026-12-24: research.md:14-20)
- [X] T002 [P] Create tests/fixtures/mgl/mg1976/short_section.mgl, fixed_section.mgl, hostile_chords.mgl and fixed_chords.mgl from T001's choices (reader tick01, 2026-12-24: tests/fixtures/mgl/mg1976/ holds the four files)

## Phase 2: Foundational

- [X] T003 Add `bool classifyRefusals = false;` to `CompileOptions` and `std::string cause; int neededBars = 0;` to `FamilyFallback` in include/midigenesis/mgl/compiler.h ("cause: section_length | chords | other | empty when classification off") (reader tick01, 2026-12-24: include/midigenesis/mgl/compiler.h:50, :108-113)
- [X] T004 In src/mgl/compiler.cpp, where a refusing cell is recorded in `familyCounts.fallbacks`, when `classifyRefusals`: when the cell's bars are below `gen::kLimitProbeMaxBars`, run the refusing engine on a copy of the cell's `StrategyInput` with `bars = gen::kLimitProbeMaxBars` → ok means candidate `section_length` (confirmed in T006 against the measured minimum; otherwise it falls through to the chords run); and in every case also on a copy whose chords are those of `gen::limitProbeInput(info, gen::LimitSituation::Song)` with the cell's bars, recording whether it succeeds (`chords` when it does and the cell is not section_length; else `other`); both runs use the cell's seed and are discarded (reader tick01, 2026-12-24: src/mgl/compiler.cpp:60-84, :947; mgl.lint_engine_limits_in_context Passed)
- [X] T005 [P] Add `std::string cause;` to `LintFinding` in include/midigenesis/mgl/lint.h and emit `"cause"` in `lintReportJson` (src/mgl/lint.cpp) only when non-empty (reader tick01, 2026-12-24: include/midigenesis/mgl/lint.h:49, src/mgl/lint.cpp:907)

## Phase 3: User Story 1 - Section too short (P1) MVP

**Independent test**: `mgl.lint_engine_limits_in_context` case section_length

- [X] T006 [US1] In the engineCells block of src/mgl/lint.cpp set `co.classifyRefusals = true`; for a candidate `section_length` look up `gen::measureEngineLimits(reg, info, gen::LimitSituation::Song).minBars` (cached per engine for this lint call); keep `section_length` only when the section's bars are below that minimum (FR-002), else re-classify the cell with the chords run result recorded by T004; word the finding "section '<s>' is <b> bar(s); engine <e> needs at least <n> bars in a song" with hint "lengthen the section to <n> bars or choose another engine"; set `cause` (reader tick01, 2026-12-24: src/mgl/lint.cpp:811-848; mgl.lint_engine_limits_in_context Passed)
- [X] T007 [US1] Create tests/mgl/lint_engine_limits_context_check.cpp case section_length (short_section: one finding, cause section_length, both numbers; fixed_section: none) and register `mgl.lint_engine_limits_in_context` in tests/mgl/CMakeLists.txt (TIMEOUT 300) with its honesty entry in tests/r6/end_user_paths/honesty-reasons.json (reader tick01, 2026-12-24: tests/mgl/CMakeLists.txt:966-970; mgl.lint_engine_limits_in_context and governance.r6_test_honesty Passed)

## Phase 4: User Story 2 - Chords (P1)

**Independent test**: case chords

- [X] T008 [US2] In src/mgl/lint.cpp word `chords` findings "engine <e> refuses the chords of section '<s>' ([code])" with hint "change the section's harmony or choose an engine that follows any chords"; `other` keeps today's text (reader tick01, 2026-12-24: src/mgl/lint.cpp:850)
- [X] T009 [US2] Case chords in tests/mgl/lint_engine_limits_context_check.cpp (hostile_chords: one finding, cause chords; fixed_chords: none) (reader tick01, 2026-12-24: lint_engine_limits_context_check.cpp:76-84; mgl.lint_engine_limits_in_context Passed)

## Phase 5: Polish

- [X] T010 Case default_unchanged: `lintPlan` with default options gives the same findings as before on all mg1976 fixtures; a default `compile` of short_section.mgl runs no classification (engine run counter via a counting registry wrapper) and its song hash equals the hash with the option explicitly off (reader tick01, 2026-12-24: lint_engine_limits_context_check.cpp:94-134; mgl.lint_engine_limits_in_context Passed)
- [X] T011 Case timing: lint with engine cells on the four fixtures stays within 2 s of the same lint with `classifyRefusals` forced off (reader tick01, 2026-12-24: lint_engine_limits_context_check.cpp:153-154; mgl.lint_engine_limits_in_context Passed)
- [X] T012 Update tests that pin `lint.engine.precondition` JSON (core.mgl_lint_engine_preconditions, cli.mgl_lint_engine_cells) only where they compare whole objects, adding the `cause` key (reader tick01, 2026-12-24: core.mgl_lint_engine_preconditions, cli.mgl_lint_engine_cells Passed)
- [x] T013 (independent reader, by reading, no fault was run: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z, no. 429 and 5415 Passed. Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.) Run core.r6_mgl_version_corpus (lint error counts unchanged, SC-002) and planted faults F1-F3; record and revert
- [x] T014 (gate 32, run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: mgl.lint_engine_limits_in_context no. 5391 and its neighbours Passed; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, block 2, kept as reads-nightB3-fixed-1230.md, sha256 fd8a6bc80f) Run the feature regex and touched-area tests through the test token

## Dependencies

T001-T005 first (T002 and T005 parallel); US1 before US2 (same lint block); Phase 5 last.

## Implementation strategy

US1 (section length) is the MVP; US2 adds chords using the same classification.
