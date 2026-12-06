# Tasks: Formatter idempotence and parse-format round-trip property suite (MG-734)

**Input**: spec.md, plan.md, data-model.md, contracts/roundtrip-check.md, research.md, quickstart.md
**Tests**: requested (test-first): `core.r6_mgl_roundtrip_properties`, `core.r6_mgl_roundtrip_shrink`.

## Phase 1: Setup

- [X] T001 Register the two tests in tests/core/CMakeLists.txt: programs `r6_mgl_roundtrip_properties` (tests/r6/mgl/roundtrip/properties_check.cpp) and `r6_mgl_roundtrip_shrink` (tests/r6/mgl/roundtrip/shrink_check.cpp) via mg_test_program, linked to mg_core, `PASS_REGULAR_EXPRESSION "<program>: OK"`, TIMEOUT 900, argument the repository root; src/mgl sources are globbed, so only a re-configure is needed for src/mgl/roundtrip_check.cpp

## Phase 2: Foundational

- [X] T002 Declare the API in include/midigenesis/mgl/roundtrip_check.h: `kRoundtripReportSchema = "midigenesis.mgl.roundtrip.v1"`, `RoundtripOptions` (compileSeed 1, fuzzSeed 20261203, fuzzSentences 5000, maxNotes 20000, `formatter` hook `std::function<FormatResult(const Document&)>` defaulting to formatText, shrink on/off), `PropertyCount` (set, property, checked, held, failed, skipped, skip reasons), `Counterexample` (property, set, seed, input_sha256, statements_before, statements_after, text), `DocumentResult`, `RoundtripReport` (per set: documents, invalid, P1..P5 counts; counterexamples; `json()`), `checkDocument`, `shrinkCounterexample`, `runRoundtripSuite`

## Phase 3: User Story 1 - the round-trip contract is measured (P1)

**Independent test**: `ctest --preset agent-ninja-release -R "^core\.r6_mgl_roundtrip_properties$"` passes with 0 failures over the three input sets.

- [X] T003 [US1] Write tests/r6/mgl/roundtrip/properties_check.cpp first: run the suite over the 24 songs in tests/fixtures/r6/main/songs/*.mgl, every `modelExamples()` text and 5,000 MG-726 valid sentences; 0 failed for P1..P5 in every set; checked + skipped = valid documents per property; every skip carries a reason; a non-loading input counts as invalid with no property scored; two runs over songs and examples give byte-identical `json()`
- [X] T004 [US1] Implement src/mgl/roundtrip_check.cpp: load with loadPlanSource (not loaded = invalid); P1 formatter(parse(f)) == f; P2 sameAst(parse(f), d); P3 sha256 of writeSmf(compositionToSmf(compile)) equal for d and parse(f) with seed 1 and the note limit (both refused = skipped `compile_refused`); P4 formatter(fromJson(toJson(d))) == f; P5 adjust_track program 5 on the first track applied to Project{d, compile(d)} and Project{parse(f), compile(parse(f))} via Transaction{revisionOf(p), ops}, formatted plans equal (no track = skipped `no_track`, compile refused = skipped `compile_refused`, both refused with the same codes = held); a formatter refusal or a parse failure of f fails P1, P2 and P4 with that reason
- [X] T005 [US1] Implement the report (`RoundtripReport::json()`, schema `midigenesis.mgl.roundtrip.v1`) and the generated-sentence input set (runGrammarFuzz valid mode, maxCases 5000, no stability or invalid runs) in src/mgl/roundtrip_check.cpp; counterexamples sorted by set, property, input sha256

## Phase 4: User Story 2 - every failure becomes a minimal stored counterexample (P1)

**Independent test**: `ctest --preset agent-ninja-release -R "^core\.r6_mgl_roundtrip_shrink$"` passes: the planted bug is found and shrunk to one track.

- [X] T006 [US2] Write tests/r6/mgl/roundtrip/shrink_check.cpp first: a test-only formatter hook that clears REGISTER on every track and then calls formatText; over the 24 songs P2 fails on a song with REGISTER; the shrunk document has exactly one track, that track has a REGISTER, re-checking it still fails P2, removing any single statement or item makes it pass (1-minimal); the default formatter finds no counterexample on the same songs; the committed sample tests/r6/mgl/roundtrip/counterexamples/planted-dropped-register.json equals the generated one (`--write` regenerates)
- [X] T007 [US2] Implement shrinkCounterexample in src/mgl/roundtrip_check.cpp: greedy delta debugging over the canonical AST JSON (depth-first, each array element and object member except `mgl_version` and required `name` fields), keep a candidate when fromJson loads it and the same property still fails, repeat until a full pass removes nothing; record property, seed, input sha256, statement counts before and after and the canonical text (the canonical JSON when no text can be produced)
- [X] T008 [US2] Generate tests/r6/mgl/roundtrip/counterexamples/planted-dropped-register.json with `mg_core_tests r6_mgl_roundtrip_shrink ROOT --write` (dump(2) + LF, fixture text only)

## Phase 5: Polish

- [X] T009 Test-count check: `ctest --preset agent-ninja-release -N -R "^core\.r6_mgl_roundtrip_(properties|shrink)$"` gives Total Tests: 2; run both and record the time of the properties test (< 900 s)
- [X] T010 Run governance and docs tests (`ctest --preset agent-ninja-release -R "^(governance|docs)\."`); update the pins manifest if the new counterexample file is classed
- [X] T011 Write evidence under .autonomy/evidence/MG-734/ (command, exit code, log sha256, revision); checklists 0 unchecked; full Release ctest at the group end

## Dependencies

T001-T002 before all; US1 (T003-T005) before US2 (T006-T008: shrinking re-uses checkDocument); Polish last.

## Parallel examples

T003 and T006 are disjoint test files ([P] possible once T002 exists).

## Implementation strategy

MVP = US1 (the measured properties). US2 adds shrinking and the stored sample. One module, two tests, no product behaviour change.

## Converge (2026-12-06)

Assessed the code against spec, plan and tasks after the group merge of main: no unbuilt requirement remains; no task appended. Full Release ctest at the merged revision 1435/1439 (failures not from this group: research.r6_e15 fails on main; test_local_detect and test_campaign pass alone; governance.r6_pin_manifest fixed by the MG-734 pins rule, governance and docs 216/216 after). Evidence: .autonomy/evidence/<id>/agent-slot4/.
