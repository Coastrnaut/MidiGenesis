# Tasks: JSON precision, UTF-8 check and deterministic ordering (MG-1024)

**Input**: Design documents from `specs/1024-mg-1024-json-precision-utf8/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/json-precision.md, quickstart.md

**Tests**: requested by the spec (SC-001..SC-005); each story's test cases are written before its code change, and the
default-mode rows of the data-model outcome table are asserted first so any default change fails.

**Start rule**: implement starts after the lead reports MG-1006 done and MG-1023 is implemented on this branch. Builds
and tests only through the token wrappers (`-DMODE=try`, `-j 8`, below-normal, ctest `-j 4 --timeout 900`).

## Phase 1: Setup

- [ ] T001 Confirm MG-1023's `include/midigenesis/core/errors.h` and `text.h` exist on the branch (MG-1023 implemented); record the base SHA in the implement commit
- [ ] T002 Create `tests/core/util/json_precision_check.cpp` with a case dispatcher (`int`, `utf8`, `order`, `float_repr`) printing `json_precision_check: OK`

## Phase 2: Foundational

- [ ] T003 Append to `tests/core/CMakeLists.txt`: `mg_test_program(mg_core_tests util_json_precision_check util/json_precision_check.cpp)`, link `mg_core`, tests `core.util_json_int`, `core.util_json_utf8`, `core.util_json_order`, `core.util_float_repr` (PASS_REGULAR_EXPRESSION `json_precision_check: OK`)
- [ ] T004 Append `json.not_int` to the registry in `include/midigenesis/core/errors.h` (append-only; registry test in `core.util_errors` updated to 12 codes)

## Phase 3: User Story 1 - Integers exact or refused (P1)

**Independent test**: `core.util_json_int`.

- [ ] T005 [US1] Write the `int` cases in `tests/core/util/json_precision_check.cpp` from the data-model outcome table: default parse of `9223372036854775807` Int, `9223372036854775808` and `-9223372036854775809` Double (today's behaviour), strict parse of the latter two `json.int_range` with message suffix ` at offset 0`; `asIntExact` on Int, `1.5` (`json.not_int`, `asInt` still 1), `1e3`, `"x"`, `null`; `fromUint64(2^63-1)` exact and `fromUint64(2^63)` `json.int_range`; `Limits{bytes, depth, elements}` aggregate form still compiles
- [ ] T006 [US1] In `include/midigenesis/core/json.h` add trailing `Limits` fields `bool strictIntegers = false; bool strictUtf8 = false;`, `static Result<Json> parseStrict(std::string_view)`, `Result<std::int64_t> asIntExact() const`, `static Result<Json> fromUint64(std::uint64_t)`, and the "in-range only" comment on `Json(std::uint64_t)` (no code change)
- [ ] T007 [US1] In `src/core/json.cpp` `number()`: when the literal has no fraction/exponent and `from_chars` into int64 gives `errc::result_out_of_range` and `lim_.strictIntegers`, fail `json.int_range` "integer out of 64-bit range at offset <start>"; otherwise keep the double fallback; implement `parseStrict`, `asIntExact`, `fromUint64`

## Phase 4: User Story 2 - Strings valid UTF-8 or refused (P1)

**Independent test**: `core.util_json_utf8`.

- [ ] T008 [US2] Write the `utf8` cases: strict parse of `"\xC3\x28"`, `"\xED\xA0\x80"`, `"\xC0\xAF"` (and the same bytes as an object key) gives `json.utf8` ` at offset 1`; `"\xC3\xA9"` and `"\xF0\x9F\x8E\xB5"` accepted and dump byte-identical; default parse accepts all (today's behaviour); `mg::text::firstInvalidUtf8` offsets on the same inputs; `mg::mgl::isValidUtf8` equals `mg::text::isValidUtf8` on all inputs
- [ ] T009 [US2] Add `isValidUtf8` and `firstInvalidUtf8` to `include/midigenesis/core/text.h` (algorithm of src/mgl/ast_json.cpp:665-688: no overlongs, surrogates, > U+10FFFF, truncated)
- [ ] T010 [US2] Replace the body of `isValidUtf8` in `src/mgl/ast_json.cpp` with a forward to `mg::text::isValidUtf8` (declaration in `include/midigenesis/mgl/ast.h` unchanged)
- [ ] T011 [US2] In the string reader of `src/core/json.cpp`, when `lim_.strictUtf8`, check the raw bytes of each string/key segment with `mg::text::firstInvalidUtf8` and fail `json.utf8` "invalid UTF-8 in string at offset <N>"

## Phase 5: User Story 3 - Stable order (P2)

**Independent test**: `core.util_json_order`.

- [ ] T012 [US3] Write the `order` cases: object {b,a,c} built in three insertion orders gives compact `{"a":..,"b":..,"c":..}` and the indented form identical across orders and equal to hand-written text; `[3,1,2]` and an array of objects keep order; serialize-parse-serialize identical; `{"a":1,"a":2}` gives `json.duplicate_key` (no code change expected)

## Phase 6: User Story 4 - One float spelling (P3)

**Independent test**: `core.util_float_repr`.

- [ ] T013 [US4] Write the `float_repr` cases: `mg::pyjson::repr` on 0.1, 1e16, 1e-5, 123456789.0, -0.0, 5e-324, 1.7976931348623157e308 equals `0.1`, `1e+16`, `1e-05`, `123456789.0`, `-0.0`, `5e-324`, `1.7976931348623157e+308`; parity of `py::floatRepr` (tools/repo_check/helpers/py_json.h, include folder only) with `pyjson::repr` on the hand list and a deterministic 100,000-value sweep (fixed-seed bit patterns, finite only)
- [ ] T014 [US4] If T013's parity holds: in `tools/repo_check/helpers/py_json.h` keep the `nan`/`inf` branch and return `mg::pyjson::repr(d)` for finite values; in `tools/repo_check/checks/ux_json.cpp` make `floatRepr` return `mg::pyjson::repr(d)` (same NaN/Infinity spelling); if parity fails, leave both and note it in the implement commit
- [ ] T015 [US4] Run the repo_check self-tests that use these helpers (targeted `ctest -R "repo_check|ux_"`, token-wrapped) and confirm unchanged results

## Phase 7: Polish

- [ ] T016 Build Release through the build token
- [ ] T017 Targeted tests through the test token: `^core\.util_`, MGL tests (`mgl`), `^core\.r6_studio`, repo_check tests touched in T015, `^(governance|docs)\.` (only the four known round8/integ failures allowed); record results
- [ ] T018 Confirm no edits under `tools/evidence/`, `tools/ledger/`, `tests/oracles/`, `src/CMakeLists.txt`, and that `Json::parse` default results are unchanged (T005/T008 default rows pass)

## Dependencies & Execution Order

- T001-T004 first. US1 and US2 both edit `src/core/json.cpp` (sequential: US1 then US2). US3 is test-only and can run
  any time after T003. US4 is independent of US1-US3.
- Within each story, the test task precedes the code task.

## Parallel Opportunities

- T012 (US3) and T013 (US4) are in different test cases and can be written in parallel with US1/US2 code work.
- T009 (text.h) and T006 (json.h) are different files.

## Implementation Strategy

MVP = US1 + US2 (AC01). Then US3 proof (AC05), then US4. One WIP commit per phase.
