# Tasks: Explicit error convention, one exit-code table and no-throw helpers (MG-1023)

**Input**: Design documents from `specs/1023-mg-1023-explicit-error-convention-exit-code/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/errors-exit-text.md, quickstart.md

**Tests**: requested by the spec (FR-002, FR-006, SC-001..SC-005); test cases are written before the headers are used.

**Start rule**: implementation (T003 onwards) starts only after the lead reports MG-1006 done. Builds and tests run
only through the build/test token wrappers from the slot root (`-DMODE=try`, `-j 8`, below-normal, ctest `-j 4
--timeout 900`, never a full ctest, never the core presets).

## Phase 1: Setup

- [X] T001 Merge state check: confirm the branch contains round8/integ and the MG-1006 merge the lead names; record the base SHA in the implement commit message (no file change)
- [X] T002 Create the test folder and empty test program `tests/core/util/errors_text_check.cpp` with a `main` that dispatches on a case name (`errors`, `text`, `exit_table_agree`, `error_boundaries`) and prints `errors_text_check: OK` on success

## Phase 2: Foundational (blocking)

- [X] T003 Register the program in `tests/core/CMakeLists.txt` (append): `mg_test_program(mg_core_tests util_errors_text_check util/errors_text_check.cpp)`, link `mg_studio_cli mg_core`, tests `core.util_errors`, `core.util_text`, `core.util_exit_table_agree`, and inside `if(TARGET mg_evidence_lib)` the include folders `tools/evidence` and `tools/repo_check` plus test `core.util_error_boundaries`; PASS_REGULAR_EXPRESSION `errors_text_check: OK`

## Phase 3: User Story 1 - One shared error vocabulary (P1)

**Goal**: registry of helper error codes and no-throw helpers. **Independent test**: `core.util_errors`.

- [X] T004 [US1] Write the `errors` cases in `tests/core/util/errors_text_check.cpp`: all 11 codes well formed ("each of the two segments starts with a lower-case ASCII letter and continues with lower-case ASCII letters, digits and `_`"), registered, unique, family in {io, json, proc} (the check iterates `kRegisteredCodes` and requires the 11 named codes to be present, so later appends such as MG-1024's `json.not_int` need no edit); `inFamily` true for `io`, false for `i` and `io.not`; `withContext("cannot open", "C:/x/song.mid")` message `cannot open: C:/x/song.mid`, empty message gives the context alone, code unchanged; `valueOr` on error and on value; `isWellFormedCode` false for `IO.x`, `io`, `io.`, `.x`, `io.x.y`, `1o.x`
- [X] T005 [US1] Create `include/midigenesis/core/errors.h` (namespace `mg::err`): convention comment (FR-004 text), the 11 code constants, `kFamilies`, `kRegisteredCodes`, `isWellFormedCode`, `isRegistered`, `makeError`, `inFamily`, `withContext`, `valueOr`; includes only `<array>`, `<string>`, `<string_view>` and `midigenesis/core/result.h`; nothing throws

## Phase 4: User Story 2 - One exit-code table (P1)

**Goal**: canonical table and agreement check. **Independent test**: `core.util_exit_table_agree`.

- [X] T006 [US2] Write the `exit_table_agree` cases: canonical rows 0..10 equal the data-model table; studio `exitTable()`, `legacyExitTable()`, `workspaceExitTable()` numbers and keys agree; every `mg::mgl::CliExit` value agrees (Generation = alias of `export`); `kRepoCheckTable` is 0 ok, 1 defects, 2 error; `disagreements` reports exactly one line for a planted table with usage = 3 and one for key `refused` on 8, naming the table
- [X] T007 [US2] Create `include/midigenesis/core/exit_codes.h` (namespace `mg::exitcode`): constants kOk..kProviderFailure, `Row`, `kTable`, `kRepoCheckTable` with the reason comment, `keyOf`, `agrees` (alias `generation` -> `export`), `disagreements`
- [X] T008 [US2] Initialise the `ExitCode` enumerators in `src/cli/studio_core.h` from `mg::exitcode` constants (values unchanged); include the new header
- [X] T009 [P] [US2] Add `static_assert`s (number and key via `mg::exitcode::agrees`) after the constants in `src/cli_ws/ws_cli.h` and `src/cli/param_parse.h`
- [X] T010 [P] [US2] Add `static_assert`s on every `CliExit` enumerator in `include/midigenesis/mgl/exit_codes.h`
- [X] T011 [P] [US2] Add `static_assert`s after the exit constants in `tools/evidence/cli.h` (values and wording unchanged)
- [X] T012 [P] [US2] In `tools/repo_check/repo_check.h` add the reason comment and `static_assert`s against `mg::exitcode::kRepoCheckTable`

## Phase 5: User Story 3 - Boundary mappings (P2)

**Goal**: one mapping per tool. **Independent test**: `core.util_error_boundaries`.

- [X] T013 [US3] Write the `error_boundaries` cases: for each of the 11 codes and for `midi.truncated` and `zzz`, the evidence mapping gives the exit and envelope code of FR-008 and message `<code>: <message>`; repo_check mapping gives 2 for all; no case gives 0 (and none gives 1 for repo_check)
- [X] T014 [US3] Create `tools/evidence/error_map.h` with `mgevidence::fromHelperError(const mg::Error&)` returning an `EvidenceError` (never thrown here); not included by any existing source
- [X] T015 [US3] Add `inline int exitForHelperError(const mg::Error&)` returning `kExitError` to `tools/repo_check/repo_check.h`

## Phase 6: User Story 4 - String helpers (P2)

**Goal**: shared ASCII helpers. **Independent test**: `core.util_text`.

- [X] T016 [US4] Write the `text` cases from spec US4 scenarios 1-5 plus empty input for every helper (`split("")` = `[""]`, `join({})` = `""`)
- [X] T017 [US4] Create `include/midigenesis/core/text.h` (namespace `mg::text`): `asciiLower`, `trim` (" \t\n\r\f\v"), `split`, `join`, `replaceAll` (empty needle returns input), `crlfToLf` (lone CR kept); header-only, standard library only
- [X] T018 [US4] Review the seven local copies (research R7: src/mgl/parser.cpp, fixits.cpp, editor.cpp, diagnostic_census.cpp; src/mcp/tool_registry.cpp, host_config.cpp, inspection_tools.cpp) against the MG-1006 caller map; for each byte-identical copy replace the local definition with `mg::text`; leave and note any copy that differs
- [X] T019 [US4] Run the MGL and MCP tests of the moved files (`ctest -R "mgl|mcp"` targeted, token-wrapped) and confirm unchanged results

## Phase 7: Polish & cross-cutting

- [X] T020 Build Release through the build token (`cmake --build --preset agent-ninja-release -j 8`)
- [X] T021 Targeted tests through the test token: `^core\.util_`, `^core\.r6_(studio_exit_codes|exit_table_unified|studio_envelope)$`, catalog tests, `^(governance|docs)\.` (only the four known round8/integ failures allowed); record results in the implement commit
- [X] T022 Confirm no file under `tools/evidence/poll/`, `tests/tools/real_validation*`, `tools/ledger/` or `src/CMakeLists.txt` changed (`git diff --stat round8/integ`), no `{code,message}` error struct definition changed (FR-013), and no `#include <Q` in the new headers

## Dependencies & Execution Order

- T001-T003 first; US1 (T004-T005) before US3 (needs `mg::err`); US2 independent of US1; US4 independent.
- Within a story the test task comes before the header task.
- T018-T019 after T017; Polish last.

## Parallel Opportunities

- T009, T010, T011, T012 touch different files ([P]).
- US2 and US4 can proceed in parallel after Phase 2.

## Implementation Strategy

MVP = US1 + US2 (the vocabulary and the agreed exit table MG-1024..1027 rely on). Then US3, then US4 and the caller
moves. One WIP commit after each phase.

## Implement notes

- Process slip (recorded on the lead's instruction, 2026-12-09): the implementation code commits (2ecdcb6c4, the
  caller-move commit and 302bbbba9) were made before `/speckit-implement` was invoked through the Skill tool. The Skill
  run then checked each task against that code and ticked only the tasks that were met. From this point on, the Skill is
  invoked before any implementation code is written.
- T019/T021 results (2026-12-09 21:22 EST, build of 4d9843472, test token, `ctest -j 4 --timeout 900`, regex
  `^core\.(util_|r6_studio_exit_codes$|r6_exit_table_unified$|r6_studio_envelope$)|mgl|mcp|json|repo_check|ux_|^(governance|docs)\.`):
  547 of 554 passed. core.util_errors, util_text, util_exit_table_agree, util_error_boundaries, r6_studio_exit_codes,
  r6_studio_envelope, r6_exit_table_unified and every mgl/mcp test passed. Failures: the four known round8/integ ones
  (r6_ledger_lint, r6_spec_frozen_at_gate, round6_migration, temp_leak); governance.r6_evidence_build_record (live
  check: build inputs changed after the MG-769 freeze, which every Round 8 branch that touches build input does); and
  two caused by MG-1026's files on the same branch (r6_pin_manifest, cmake_script_policy), fixed in 491c7ba9d and
  1bed3821e and re-run with MG-1026.

## Phase 8: Convergence

- [X] T023 Add hand-written `text` cases in `tests/core/util/errors_text_check.cpp` so that asciiLower, trim, split, join, replaceAll and crlfToLf each have at least 3 cases including an empty input per SC-005 (partial)
- T023 result: core.util_text passed (2026-12-09, build of 4f312b86a; 43/43 targeted tests incl. all core.util_*).
