# Tasks: Simple-id checks without regex and retained-regex bounds (MG-1032)

**Input**: Design documents from `specs/1032-mg-1032-simple-id-checks-without-regex/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/simple-id.md, quickstart.md

**Tests**: requested by the spec (SC-001..SC-005); hand tables and the minimization oracle come before each rewrite.

**Start rule**: implement starts after MG-1031 is implemented on this branch (pipelined Spec Kit). Builds and tests only
through the token wrappers. Holdout data is never read, listed or opened: the registration test writes synthetic records
under a temporary root only.

## Phase 1: Setup

- [X] T001 Confirm MG-1031 is implemented on the branch (head SHA recorded in the implement commit)

## Phase 2: Foundational

- [X] T002 Append `id.malformed` (family `id`) to `include/midigenesis/core/errors.h` (`kIdMalformed`, `kFamilies` gains `"id"`, append-only)
- [X] T003 Create `include/midigenesis/core/simple_id.h` and `src/core/simple_id.cpp` (`mg::ids`: `isLowerHex`, `isPrefixedHex`, `parseNumbered`, `parseFeatureId` = `MG-` 3..18 with "no leading `0` when more than 3 digits", `parseExperimentId` = `E` 2..3 with "no leading `0` when 3 digits"); messages per contract (`<what> '<printable s>': <reason>`, non-printable bytes `\xNN`)
- [X] T004 Register in `tests/core/CMakeLists.txt`: `util_simple_id_check` (`core.util_simple_id`), `mg1032_registration_check` (`core.mg1032_registration`, links `mg_core` and the MCP library), `prompt_minimization_parity_check` (`core.prompt_minimization_parity`), `mg1032_schema_bounds_check` (`core.mg1032_schema_bounds`); PASS_REGULAR_EXPRESSION `<program>: OK`

## Phase 3: User Story 1 - Simple ids by explicit ASCII grammar (P1)

**Independent test**: `core.util_simple_id`.

- [X] T005 [US1] Write `tests/core/util/simple_id_check.cpp`: >= 30 rows (MG-999 -> 999, MG-1000 -> 1000, MG-099, E02 -> 2, E100; refusals MG-99, mg-999, MG--999, MG-+999, MG- 999, `MG-999 `, full-width and Arabic-Indic digits, MG-0999, MG- + 25 digits, E2, E0002, E-02, E012 (3 digits with a leading zero: refused), empty; `s_`+32 hex ok, upper hex, 31/33 digits, `p_` prefix, trailing `\n`, embedded NUL; 64-hex digest ok/63/upper) with the expected reason substring; also asserts `id.malformed` is registered
- [X] T006 [US1] Build; run `core.util_simple_id` and `core.util_errors`

## Phase 4: User Story 2 - Malformed registrations refused before work (P1)

**Independent test**: `core.mg1032_registration`.

- [X] T007 [US2] Write `tests/core_standalone/mg1032_registration_check.cpp`: (a) holdout: build a temp root with a synthetic `tests/fixtures/r6/holdout/sealed.sha256` (and synthetic small files) and call `mg::analysis::corpus::holdoutVerify` with a stub `GitQuery`; cases: upper-case hash, 63-digit hash, one space, folder `other/`, `songs/..`, `songs/.`, `songs/a/b`, duplicate path, unsorted, missing `set` line, CR byte, no final newline, bad set hash -> `corpus.holdout_record` with the expected message; a well-formed record gives today's outcome; (b) MCP: summary URIs with malformed ids, extra segment, query, trailing slash -> not found; prompt arguments with malformed `session_id`/`project_id`/`candidate_id` -> argument error naming the argument; well-formed ids reach the session lookup as today
- [X] T008 [US2] Rewrite the line parser in `src/analysis/corpus_holdout.cpp` (`parseHashLine`, `parseSetLine` with `mg::ids::isLowerHex`), keep every message, refuse names `.` and `..`; remove `<regex>`
- [X] T009 [US2] Rewrite the summary URI match (literal `midigenesis://session/`, id, `/project/`, id, `/summary`, exact length) and the prompt argument checks in `src/mcp/resources.cpp` with `mg::ids::isPrefixedHex(v, "s_"|"p_"|"c_", 32)`; remove `<regex>`
- [X] T010 [US2] Build; run `core.mg1032_registration`, the MCP resource/prompt tests and the corpus/holdout tests (`mcp\.`, `holdout`, `corpus`)

## Phase 5: User Story 3 - Prompt minimization without regex (P2)

**Independent test**: `core.prompt_minimization_parity`.

- [X] T011 [US3] Write `tests/core_standalone/prompt_minimization_parity_check.cpp`: the old function copied as an oracle (its three regexes) and >= 25 table cases (research R6) plus 1 MB adversarial texts (`sk-` repeated, `a:` repeated, `passw` repeated, `private ` repeated); identical `optional<string>` answers; texts with invalid UTF-8 bytes give the same answer; each adversarial < 1 s when `NDEBUG`
- [X] T012 [US3] Rewrite the drive, `sk-` and credential-word checks of `promptMinimizationViolation` in `src/orchestration/role.cpp` as explicit scans (keep check order and texts); remove `<regex>` if unused elsewhere in the file
- [X] T013 [US3] Build; run `core.prompt_minimization_parity` and the orchestration role tests

## Phase 6: User Story 4 - Retained regex listed with bounds (P2)

**Independent test**: `core.mg1032_schema_bounds`, `governance.r8_regex_census`, `governance.r8_regex_census_selftest`.

- [X] T014 [US4] Write `tests/core_standalone/mg1032_schema_bounds_check.cpp`: pattern of 256 bytes accepted, 257 refused (`mgl.jsonschema.unsupported`); `(a)\1`, `(a+)+`, `(a*)*b`, `(a*b+)*`, `(.*)*` refused; `^[0-9]+(,[0-9]+)*$` and `(ab?)+` accepted (a required atom in the group); value of 4,096 bytes checked, 4,097 -> `mgl.jsonschema.pattern_bound`; > 64 distinct patterns validated in a row, then `mg::mgl::schemaPatternCacheSize()` <= 64; every `pattern` in the shipped `resources/` schemas accepted
- [X] T015 [US4] Implement the bounds in `src/mgl/schema.cpp` (`patternRisk` scan, value bound, cache cap 64 cleared when full, and `std::size_t schemaPatternCacheSize()` declared in `include/midigenesis/mgl/schema.h` for the test: the size of the calling thread's cache)
- [X] T016 [US4] Unit-check the risk scan on hand patterns in the same test (escaped `\(`, a class `[(+]`, `(?:...)`, outer `{2}` bounded vs `{2,}` unbounded) so the rule of FR-007 is exact
- [X] T017 [US4] Add `--reviewed-files` to `tools/repo_check/checks/regex_census.cpp` (defect `regex-census: unreviewed pattern in <file>:<line> digest <digest>`, exit 1; missing file is a defect) and the self-test case `unreviewed-pattern-defect`
- [X] T018 [US4] Pass `--reviewed-files src/orchestration/role.cpp,src/mcp/resources.cpp,src/analysis/corpus_holdout.cpp,src/mgl/schema.cpp` in `tests/repo_check/batches/r8-g2.cmake`; add the schema.cpp row (file, digest from the census output, purpose "MGL JSON-schema pattern keyword: data-supplied pattern, <= 256 bytes, no back-reference or nested unbounded group, value <= 4096 bytes", reviewer `MG-1032`) to `tests/governance/r8/regex-purposes.tsv`
- [X] T019 [US4] Re-run `cmake --preset windows-msvc-ninja` (CMake file changed); build; run `core.mg1032_schema_bounds`, `unit.test_mgl_schema`, `governance.r8_regex_census*`

## Phase 7: Polish

- [X] T020 Targeted suite: feature tests, `^(governance|docs)\.`, `mcp\.`, `mgl`, `orch`, `corpus|holdout`, `core.util_`; record results (expected failure `governance.r6_evidence_build_record`)
- [X] T021 `grep -n "<regex>"` in role.cpp, resources.cpp, corpus_holdout.cpp finds none (SC-004)

## Dependencies

- Setup -> Foundational (T002, T003) -> US1 -> US2 (uses `mg::ids`) -> US3 -> US4 -> Polish. US3 and US4 are independent
  of US2 (different files) and may run in either order.

## Parallel opportunities

- T011 and T014 (test files) can be written while T008/T009 are in progress.

## Implementation strategy

MVP = US1 + US2 (the id module MG-1042 waits on, plus the registration refusals).

## Phase 8: Convergence

- [X] T022 Record in research.md the two reversible defaults of the schema bounds: a plain (unquantified) group whose content has an all-quantified alternative counts as quantified, so `((a+))*` is refused (stricter than the literal FR-007 wording), and the compiled-pattern cache drops its oldest entry (spec edge case) rather than clearing when full per FR-007, T015 (contradicts)
