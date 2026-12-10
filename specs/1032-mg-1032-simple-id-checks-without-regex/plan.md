# Implementation Plan: Simple-id checks without regex and retained-regex bounds

**Branch**: `round8/mg-1031-1032-scanner` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1032-mg-1032-simple-id-checks-without-regex/spec.md`

## Summary

1. **Simple ids in core**: new `include/midigenesis/core/simple_id.h` + `src/core/simple_id.cpp` (`mg::ids`):
   `isLowerHex(s, n)`, `isPrefixedHex(s, prefix, n)`, `parseNumbered(s, prefix, minDigits, maxDigits)` returning
   `Result<std::uint64_t>` with code `id.malformed` (appended to the MG-1023 registry, new family `id`), and the named
   grammars `parseFeatureId` (`MG-`, 3..18) and `parseExperimentId` (`E`, 2..3). Grammar in
   [contracts/simple-id.md](contracts/simple-id.md).
2. **MCP** (`src/mcp/resources.cpp`): the summary URI is split by literal prefix/infix/suffix and its two ids checked
   with `isPrefixedHex`; prompt arguments use `isPrefixedHex`. Outputs byte-identical.
3. **Corpus holdout record** (`src/analysis/corpus_holdout.cpp`): `parseHashLine` and `parseSetLine` with explicit
   field checks; messages unchanged; file names `.` and `..` refused (spec FR-005).
4. **Prompt minimization** (`src/orchestration/role.cpp`): drive-letter, `sk-` key and credential-word checks as explicit
   scans with today's exact semantics (`\b` before `sk-`, `\s` after `bearer`, `passw(or)?d`, `private\skey`), the
   credential word reported lower-cased as today.
5. **Schema pattern bounds** (`src/mgl/schema.cpp`): before compiling, refuse patterns longer than 256 bytes, with a
   back-reference (`\1`..`\9`, `\k<`), or with a repeated group whose content is all repeated atoms (a small linear scan of the
   pattern text, the same high-risk rule as the MG-1006 census); refuse values over 4,096 bytes with
   `mgl.jsonschema.pattern_bound`; the thread-local cache keeps at most 64 compiled patterns (cleared when full; `schemaPatternCacheSize()` reports the
   calling thread's size for the test).
6. **Retained-regex review** (`tools/repo_check/checks/regex_census.cpp`): option `--reviewed-files A,B,...`; a pattern
   in a named file without a purpose row is a defect (exit 1, `unreviewed pattern in <file>:<line> digest <d>`); self-test
   case added. `tests/repo_check/batches/r8-g2.cmake` passes the four files; `tests/governance/r8/regex-purposes.tsv`
   gains the one retained row (schema.cpp's dynamic `pattern` construction, with its bound).
7. **Tests**: new `tests/core/util/simple_id_check.cpp` (`core.util_simple_id`: the hand id table),
   `tests/core_standalone/mg1032_registration_check.cpp` (`core.mg1032_registration`: synthetic holdout records in a temp
   root, MCP URIs and prompt arguments), `tests/core_standalone/prompt_minimization_parity_check.cpp`
   (`core.prompt_minimization_parity`: old regex oracle vs new, plus 1 MB adversarial timing), schema bound cases in
   `tests/core_standalone/mg1032_schema_bounds_check.cpp` (`core.mg1032_schema_bounds`: limits plus every shipped
   schema's patterns accepted).

## Technical Context

**Language/Version**: C++20 (MSVC of record)

**Primary Dependencies**: standard library; MG-1023 `core/result.h`, `core/errors.h`; MG-1031 is the ordering
predecessor (same branch; `role.cpp`'s scans follow the secret-scan style but keep their own detection grammar so the
answers stay identical)

**Storage**: N/A (tests write synthetic records only under a temporary folder)

**Testing**: the four new CTest entries; regression `mcp.*` resource/prompt tests, `unit.test_mgl_schema`,
`r6.holdout*`/`r7` corpus tests, `orchestration` role tests, `governance.r8_regex_census*`

**Target Platform**: Windows x64 (record), Linux, macOS (dev)

**Project Type**: core library + MCP + repo_check tool

**Performance Goals**: id checks O(length); 1 MB adversarial minimization texts < 1 s

**Constraints**: messages and codes of MCP, corpus and schema unchanged for existing cases; Qt-free core; never read,
list or open holdout data (synthetic records in temp folders only); no `src/CMakeLists.txt` edit (module globs)

**Scale/Scope**: 1 new header + 1 source; 4 product files edited; 1 tool file; 1 batch cmake; 1 TSV; 4 test sources and
their registrations

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I Native toolchains: standard C++20. PASS
- II Deterministic Qt-free core: `mg::ids` pure and Qt-free. PASS
- III Modular: callers keep their public behaviour; MCP outputs byte-identical. PASS
- IV MIDI correctness: not touched. PASS
- V Test-first: hand tables and the minimization oracle precede the rewrites. PASS
- VI Honest quality: the one stricter outcome (`.`/`..`) is stated. PASS
- VII Provenance and privacy: holdout data never opened (tests synthetic); minimization answers identical. PASS
- Shared files: none of S1..S15 edited except the MG-1006 census check (its own option) and its batch file. PASS

Post-design re-check: unchanged, all PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1032-mg-1032-simple-id-checks-without-regex/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/simple-id.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/core/simple_id.h     NEW
src/core/simple_id.cpp                   NEW
include/midigenesis/core/errors.h        append id.malformed, family id
src/mcp/resources.cpp                    URI split + id checks (no <regex>)
src/analysis/corpus_holdout.cpp          explicit line parser (no <regex>)
src/orchestration/role.cpp               promptMinimizationViolation scans (no <regex>)
src/mgl/schema.cpp                       pattern/value bounds, bounded cache
tools/repo_check/checks/regex_census.cpp --reviewed-files + self-test case
tests/repo_check/batches/r8-g2.cmake     pass --reviewed-files
tests/governance/r8/regex-purposes.tsv   retained row(s)
tests/core/util/simple_id_check.cpp, tests/core_standalone/mg1032_*_check.cpp,
tests/core_standalone/prompt_minimization_parity_check.cpp, registrations in tests/core/CMakeLists.txt
```

**Structure Decision**: id grammar in core so MG-1042 and tools share it; each caller keeps its own error codes.

## Complexity Tracking

No constitution violations.
