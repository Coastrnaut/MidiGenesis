# Tasks: whole-number parameters refused on every path (MG-1971)

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d (C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4), tests no. 427, 428, 5384 and 5385 Passed. "night B3" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, block 2 (kept as reads-nightB3-fixed-1230.md, sha256 fd8a6bc80f), read at cd0451833d. Ticked by hand from that report on 2026-12-30.

**Input**: specs/1971-mg-1971-mgl-plan-and-diagnostics-system-guard-part-2-of--part-5/ (plan.md, spec.md, research.md, data-model.md, contracts/integer-params.md)

**Tests**: requested by the ledger acceptance.

**Feature CTest regex**: `^(mgl\.integer_param_fraction(_audit)?|core\.r6_mgl_(version_corpus|migration_registry))$`;
touched areas when an engine's ParamSpec changes: `^(cli\.|mcp\.|catalog\.)` and `^governance\.(interface_index|r6_test_honesty)$`.

**Planted faults** (run once each, record the failing test in research.md, revert):
- F1: `paramValue`-equivalent check skipped for section overrides (src/mgl/arrangement.cpp) → `mgl.integer_param_fraction` fails on override_param.mgl.
- F2: the audit probes only k1 → `mgl.integer_param_fraction_audit` misses the test strategy that floors above the midpoint.
- F3: the test strategy floors an unmarked parameter → `mgl.integer_param_fraction_audit` must report it (the case asserts the report).

## Phase 1: Setup

- [x] T001 (gate 32; night B3) Create tests/fixtures/mgl/mg1971/ plan templates track_param.mgl, override_param.mgl, json_param.json and truncated_param.mgl with a placeholder engine and parameter that the check program fills at run time from the first built-in strategy that has an `integer` (or `truncated`) ParamSpec
- [x] T002 (gate 32; night B3) [P] Create the empty, sorted allow-list tests/mgl/integer_param_fraction_allow.txt with a header line "engine<TAB>param<TAB>reason"

## Phase 2: Foundational

- [x] T003 (independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z, no. 5408, 5409 and 4651 Passed) Create tests/mgl/integer_param_fraction_check.cpp with cases `paths` and `audit` (prints "integer_param_fraction_check <case>: OK") and register `mgl.integer_param_fraction` (paths) and `mgl.integer_param_fraction_audit` (audit, TIMEOUT 300) in tests/mgl/CMakeLists.txt, linking mg_core; add the honesty entry in tests/r6/end_user_paths/honesty-reasons.json and, if dropped by the core filter, rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv
  Note in place of "add the honesty entry ..." (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, sha256 fd8a6bc80f, read at cd0451833d; box left open for a re-read): No honesty entry is needed: governance.r6_test_honesty passes without one.

## Phase 3: User Story 1 - Every path refuses 2.7 (P1) MVP

**Independent test**: `mgl.integer_param_fraction`

- [x] T004 (gate 32; night B3) [US1] Case `paths` in tests/mgl/integer_param_fraction_check.cpp: `mgl::checkPlan` on the filled track, override and JSON plans gives `mgl.sem.param_integer` naming the parameter with hint "use 2 or 3" and no compile; `gen::checkStrategyParam(info, name, 2.7)` gives `params.integer` (the function the CLI `--param` parser src/cli/param_parse.cpp and src/mcp/tools/generator_tools.cpp use); the truncated plan gives `mgl.sem.param_truncated` "is played as 2" and compiles; 3.0 is accepted; a fractional value out of range gives `mgl.sem.param_range` first
- [x] T005 (gate 32; night B3) [US1] If T004 finds a path without the refusal, fix it in that path's file (src/mgl/semantic.cpp, src/mgl/arrangement.cpp or src/generators/engines/math_engines.cpp) with the same code and message

## Phase 4: User Story 2 - No engine rounds silently (P2)

**Independent test**: `mgl.integer_param_fraction_audit`

- [x] T006 (gate 32; night B3) [US2] Case `audit` in tests/mgl/integer_param_fraction_check.cpp: for each enabled strategy of `GeneratorRegistry::builtin()` and each ParamSpec with `!integer && !truncated && max - min >= 1`, run the strategy on `gen::catalogFixtureInput(info)` at k and k+0.5 for k1 = ceil(min), k2 = floor((min+max)/2), k3 = floor(max) - 1 (clamped inside the range), opt-in parameters on; identical notes (start, duration, pitch, velocity) on all three pairs = suspect; fail on suspects absent from tests/mgl/integer_param_fraction_allow.txt, printing "suspect <engine> <param>"
- [x] T007 (gate 32; night B3) [US2] Planted strategy in the same case: a local `GeneratorRegistry` with `add(...)` of a test strategy that floors an unmarked parameter; the audit must report it
- [x] T008 (gate 32; night B3) [US2] For every real suspect: set `truncated = true` in its ParamSpec in src/generators/engines/ (or `integer = true` when no corpus document under tests/r6/mgl/versions/docs and no MGL fixture gives it a fraction), or add an allow-list row with a reason; regenerate the catalogue references under tests/resources/generated/reference/catalog/ with the existing generated-reference update

## Phase 5: Polish

- [x] T009 (gate 32; night B3) Run `core.r6_mgl_version_corpus` and `core.r6_mgl_migration_registry`; outcomes and song hashes unchanged
- [x] T010 (independent reader, by reading, no fault was run: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z, no. 5408 and 5409 Passed. Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.) Run planted faults F1-F3 and record them in research.md; revert
- [x] T011 (gate 32; night B3) Run the feature regex and touched-area tests through the test token

## Dependencies

T001-T003 first; US1 (T004-T005) and US2 (T006-T008) are independent; T008 after T006; Phase 5 last.

## Implementation strategy

US1 is the MVP (proves the AC on every path); US2 closes the cause.
