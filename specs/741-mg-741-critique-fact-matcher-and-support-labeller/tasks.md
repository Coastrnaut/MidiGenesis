# Tasks: Critique fact matcher and support labeller (MG-741)

**Input**: specs/741-mg-741-critique-fact-matcher-and-support-labeller/ (spec.md, plan.md, data-model.md,
contracts/matcher-api.md, quickstart.md)
**Tests**: requested (test-first): `core.r6_critique_match`

## Phase 1: Setup

- [x] T001 Merge main once MG-723 (splitter, include/midigenesis/orchestration/critique_check.h) and MG-701 (tests/r6/critique/validation_set/manifest.json) are both present (`git log main --oneline --grep MG-701`); resolve and commit the merge at once
- [x] T002 Add `tests/r6/critique/matcher/validation-report.json text eol=lf` to .gitattributes

## Phase 2: Foundational

- [x] T003 Declare the API of contracts/matcher-api.md in include/midigenesis/orchestration/critique_check_match.h (CritiqueFact kind "metric|located|direction", direction "above|below", CritiqueSection startBar <= endBar inclusive, CritiqueFactSet, CritiqueMatch label "supported|contradicted|unsupported|not_checkable"), with a stub src/orchestration/critique_check_match.cpp added to the mg_core sources in src/CMakeLists.txt

## Phase 3: User Story 1 - each statement gets a label and the fact it used (P1) MVP

**Independent test**: planted statements of every label and reason against planted facts.

- [x] T004 [US1] Write tests/r6/critique/matcher/matcher_check.cpp planted cases: acceptance scenarios US1-1..6, wrong bar span outside the section, rises/falls -> unsupported/no_fact, integer precision 0.5, percent precision, advice with and without post facts, empty statements, song without facts, byte-identical JSON across two runs; register `core.r6_critique_match` (program r6_critique_match_check, args --root and --out <build>/r6_critique_match) in tests/core/CMakeLists.txt; confirm it fails against the stub
- [x] T005 [US1] Implement matchCritique in src/orchestration/critique_check_match.cpp with the FR-003 order (not_checkable -> unknown_metric -> no_fact -> locator -> direction -> number with |stated - measured| <= precision + 1e-9 -> supported; no_claim), the D2 fact choice and D3 locator rule
- [x] T006 [US1] Implement critiqueMatchesJson (sorted keys, fixed number format) and critiqueFactSetFromJson (MG-701 facts.json song entry: facts, sections) in src/orchestration/critique_check_match.cpp

## Phase 4: User Story 2 - the frozen set is scored once and kept (P1)

**Independent test**: the set scored through its manifest; the report equals the committed first run.

- [x] T007 [US2] Extend tests/r6/critique/matcher/matcher_check.cpp: read tests/r6/critique/validation_set/manifest.json, verify every file sha256 (refuse naming the file on a mismatch or a missing file; planted mismatch in a temp copy), split each statement's text with splitCritique, match against its song's facts, score against the construction label, fail on any constructed contradicted or unsupported statement labelled supported, time the 600 statements (< 1 s, SC-005)
- [x] T008 [US2] Write the report (schema midigenesis.r6.critique_match_report.v1: set_sha256, n, agreement, confusion, disagreements, supported_from_contradicted_or_unsupported) into the --out dir on every run and compare it byte for byte with tests/r6/critique/matcher/validation-report.json; `--write` writes the committed copy and refuses when it exists
- [x] T009 [US2] First scored run with --write; commit tests/r6/critique/matcher/validation-report.json unchanged afterwards (no tuning); list the disagreements in tests/r6/critique/matcher/README.md

## Phase 5: Polish

- [x] T010 Pins-manifest class for the report (`cmake -DCLASS=pins -P cmake/goldens_update.cmake` on a clean tree) in tests/fixtures/pins-manifest.json
- [x] T011 Build (agent-ninja-release via the build token) and run `ctest --preset agent-ninja-release -R "^(core\.r6_critique_match)" --timeout 900`; keep the log as evidence (.autonomy/evidence/MG-741/)

## Dependencies

T001 -> T002, T003 -> T004 -> T005, T006 -> T007 -> T008 -> T009 -> T010 -> T011. US2 needs US1.
Parallel: T002 and T003 touch different files ([P] in practice once T001 is done).

## Implementation strategy

MVP is US1 (planted cases). US2 adds the frozen-set score and the one-time report. Implement waits for T001.

## Implementation notes

- T001: MG-701 on main (8a3cbd442) and MG-723 implemented on this branch; main merged (e73b305da).
- T003: no source-list edit: src/CMakeLists.txt globs src/orchestration/*.cpp into mg_core.
- T004/T005: the planted cases ran against the matcher before the set was scored; all pass.
- T009: the first scored run (2026-12-06) agrees 600/600 with the construction labels, 0 disagreements, 0 constructed
  contradicted or unsupported statements labelled supported; written once with --write; a second --write refuses.
  No matcher change was made between the first scored run and the write.
- T010: pins rule (class input: set_sha256 is the provenance of the scored set) plus the generated files entry.
- SC-005: the 600 statements take about 0.06-0.1 s.
- T011: full Release ctest on the merged branch: 1562/1562 passed (named tests and governance/docs included).

## Phase 6: Convergence

- [x] T012 Match a statement naming two metrics to the first registry metric by position (the longest at the same position) and record the others (`otherMetrics`, JSON `other_metrics`) in src/orchestration/critique_check.cpp and include/midigenesis/orchestration/critique_check.h, with a planted two-metric case in tests/r6/critique/matcher/matcher_check.cpp; the committed first-run report must stay byte-identical, per spec Edge Cases (partial)
