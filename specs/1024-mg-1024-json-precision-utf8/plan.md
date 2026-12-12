# Implementation Plan: JSON precision, UTF-8 check and deterministic ordering

**Branch**: `round8/mg-1023-1027-errors-helpers` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1024-mg-1024-json-precision-utf8/spec.md`

## Summary

Extend the core `mg::Json` with opt-in strictness and exact accessors, without changing the default behaviour:

- `Json::Limits` gains two trailing fields `strictIntegers = false` and `strictUtf8 = false` (trailing, so the existing
  aggregate initialisers `Limits{bytes, depth, elements}` in src/analysis/brief_adherence.cpp:304, :617 keep working);
  `Json::parseStrict(text)` sets both. In `number()` an integer literal whose int64 conversion overflows fails with
  `json.int_range ... at offset <start>` when `strictIntegers`; in the string reader, raw bytes are checked with the
  one validator when `strictUtf8` (`json.utf8 ... at offset <first bad byte>`).
- `Result<std::int64_t> Json::asIntExact() const` (Int only, else `json.not_int`) and
  `static Result<Json> Json::fromUint64(std::uint64_t)` (`json.int_range` above INT64_MAX). The `Json(std::uint64_t)`
  constructor gets a comment "in-range only", no code change.
- `mg::text::isValidUtf8` and `mg::text::firstInvalidUtf8` (returns the offset or `npos`) join `core/text.h` (MG-1023),
  copied from src/mgl/ast_json.cpp:665; the mgl function body becomes a forward (name and declaration in mgl/ast.h kept).
- `json.not_int` appended to the MG-1023 registry in `core/errors.h`.
- Float spelling: `tools/repo_check/helpers/py_json.h` `floatRepr` and `tools/repo_check/checks/ux_json.cpp`
  `floatRepr` keep their non-finite branches and forward finite values to `mg::pyjson::repr` only if the parity test
  (finite hand list plus a deterministic 100,000-value sweep) shows identical output; otherwise they stay and the plan
  notes it.
- New test program `tests/core/util/json_precision_check.cpp` with tests `core.util_json_int`, `core.util_json_utf8`,
  `core.util_json_order`, `core.util_float_repr`.

## Technical Context

**Language/Version**: C++20 (MSVC record; GCC/Clang/Apple Clang dev)

**Primary Dependencies**: standard library (`<charconv>`); mg_core JSON and `pyjson`; MG-1023 headers

**Storage**: N/A

**Testing**: one CTest program in the `mg_core_tests` runner; existing JSON-consuming tests (MGL, studio, repo_check
self-tests) are the no-change regression

**Target Platform**: Windows x64 (record), Linux, macOS (dev)

**Project Type**: core library

**Performance Goals**: none measured (paid window); strict checks cost nothing when off (one branch per number and
string)

**Constraints**: default parse and dump byte-identical to today; Qt-free; no edit of tools/evidence, tools/ledger,
tests/oracles; no new source file in mg_core (no S6 edit)

**Scale/Scope**: 2 core files edited (json.h, json.cpp), 2 MG-1023 headers extended (text.h, errors.h), 1 mgl source
forward, 2 repo_check copies forwarded (conditional), 1 new test file and its registration

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I Native toolchains: standard C++20 (`std::from_chars`), all platforms. PASS
- II Deterministic core: default behaviour unchanged; strict mode is deterministic; Qt-free. PASS
- III Modular: opt-in options and new accessors; no caller forced to change. PASS
- IV MIDI correctness: MGL validator results unchanged (same algorithm, forward only). PASS
- V Test-first: fixture tests written before the parser change (tasks order); default-mode results recorded first. PASS
- VI Honest quality: no claim that strict mode is in use anywhere yet (FR-011). PASS
- VII Provenance: no secrets involved. PASS
- Scope: S6/S2/S9 untouched; repo_check edits are helper bodies only (S1 is the registration list, not touched). PASS

Post-design re-check: unchanged, all PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1024-mg-1024-json-precision-utf8/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/json-precision.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/core/json.h        Limits fields, parseStrict, asIntExact, fromUint64, uint64 ctor comment
src/core/json.cpp                      strict branches in number() and the string reader; new members
include/midigenesis/core/text.h        isValidUtf8, firstInvalidUtf8 (MG-1023 header extended)
include/midigenesis/core/errors.h      append json.not_int
src/mgl/ast_json.cpp                   isValidUtf8 body forwards to mg::text
tools/repo_check/helpers/py_json.h     floatRepr finite branch -> mg::pyjson::repr (if parity holds)
tools/repo_check/checks/ux_json.cpp    same (if parity holds)
tests/core/util/json_precision_check.cpp   NEW
tests/core/CMakeLists.txt              append registration
```

**Structure Decision**: edits stay inside existing files and the MG-1023 headers; one new test file.

## Complexity Tracking

No constitution violations.
