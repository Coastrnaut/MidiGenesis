# Tasks: mg_ledger library, validate and the byte-for-byte differential harness (MG-837, R6-261)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/mg_ledger-cli.md, quickstart.md
**Tests**: required (test-first). Named tests: `governance.r6_ledger_cpp_roundtrip`,
`governance.r6_ledger_cpp_validate_diff`, `governance.r6_ledger_cpp_negative`.

## Phase 1: Setup

- [X] T001 Create tools/CMakeLists.txt (`add_subdirectory(ledger)`, portable-rule header comment), tools/ledger/CMakeLists.txt (`mg_ledger_lib` static library and `mg_ledger` executable, `mg_apply_flags`, no install, no Qt, no mg_core) and add `add_subdirectory(tools)` inside `if(MIDIGENESIS_BUILD_TESTS)` in CMakeLists.txt with the same lines as MG-836
- [X] T002 Create cmake/MidiGenesisLedger.cmake with `mg_ledger_diff_command(<out-var> NAME COMMAND [CASES] [REPORT] [NATIVE_EOL])` (the caller writes a literal `add_test(NAME ...)` for the static test-name readers) and the harness path variables, and tests/ledger_cpp/CMakeLists.txt included from tests/CMakeLists.txt (registration only when `Python3_EXECUTABLE` is set for the Python-using tests)

## Phase 2: Foundational (library pieces every story needs)

- [X] T003 [P] Implement the ordered JSON value, parser (Python `json.loads` rules: whitespace ` \t\n\r`, NaN/Infinity, strict control characters, surrogates, duplicate key = last value at first position) and writer (`json.dumps(v, indent=2)`, ensure_ascii, Python float repr) in tools/ledger/json.h and tools/ledger/json.cpp
- [X] T004 [P] Implement Python value semantics (`str()`, `repr()`, equality with `0 == 0.0 == False`, truthiness, `int()` of a string, `strip()`) in tools/ledger/pyfmt.h and tools/ledger/pyfmt.cpp
- [X] T005 [P] Implement SHA-256 of a file in tools/ledger/sha256.h and tools/ledger/sha256.cpp
- [X] T006 [P] Implement text helpers (read bytes, universal newlines, UTF-8 strict/replace decode, cp1252 decode and encode, splitlines boundaries, Unicode whitespace and word classes) in tools/ledger/text.h and tools/ledger/text.cpp
- [X] T007 [P] Implement `run_git(root, args, stdin)` through the C library popen with platform quoting and temp-file stdin/stderr (no Win32, no cmd/powershell named) in tools/ledger/process.h and tools/ledger/process.cpp
- [X] T008 Implement paths (root discovery, `MG_LEDGER_PATH`, `MG_PLAN_PATH`, `MG_ID_MAP_PATH`), ledger load/save with the input line ending in tools/ledger/ledger.h and tools/ledger/ledger.cpp
- [X] T009 Implement `main` with `--root`, `validate`, `roundtrip IN OUT`, exit 2 on usage errors and the internal-error rule (stderr reason, empty stdout, exit 1) in tools/ledger/main.cpp

## Phase 3: User Story 1 - The ledger survives a C++ round trip unchanged (P1)

**Independent test**: `governance.r6_ledger_cpp_roundtrip`

- [X] T010 [US1] Write the writer corpus tests/ledger_cpp/fixtures/writer-corpus.json, its expected output tests/ledger_cpp/fixtures/writer-corpus.expected.json (generated once by Python `json.dumps(json.loads(x), indent=2) + "\n"`) and the generation note tests/ledger_cpp/fixtures/README.md
- [X] T011 [US1] Write tests/ledger_cpp/roundtrip.cmake (real ledger, the three historical ledgers via `git show <round4|round5|round6 baseline_revision>:.autonomy/ledger.json` with OUTPUT_FILE, the writer corpus; `file(SHA256)` compare; `EXPECT_DIFFERENT` mode) and register `governance.r6_ledger_cpp_roundtrip` (TIMEOUT 300); confirm it fails before T012
- [X] T012 [US1] Complete the writer and loader until the round trip is byte-identical for all five inputs (tools/ledger/json.cpp, tools/ledger/ledger.cpp)

## Phase 4: User Story 2 - `mg_ledger validate` agrees with `ledger.py validate` (P1)

**Independent test**: `governance.r6_ledger_cpp_validate_diff`

- [X] T013 [US2] Write the differential harness tests/ledger_cpp/ledger_diff.cmake (scratch copies, both tools through `cmake -E env MG_LEDGER_PATH=...`, exit code, stdout line for line with CRLF folded, `file(SHA256)` of both copies vs each other and the input, needle and exit-code check per case, `REPORT` Markdown table, `PERTURB_CPP`, `NATIVE_EOL`, per-case `CASE_ENV` extra environment such as `MG_PLAN_PATH`/`MG_ID_MAP_PATH`)
- [X] T014 [P] [US2] Write the planted cases 00-14 and 36 (test_ledger.py defects, valid real ledger, divergence) in tests/ledger_cpp/cases/validate/*.cmake per data-model.md
- [X] T015 [P] [US2] Write the planted cases 15-27 (test_round2_audit.py defects: private manifest and spec copies under the case folder) in tests/ledger_cpp/cases/validate/*.cmake
- [X] T016 [P] [US2] Write the planted cases 28-35 and 37-38 (environment overrides: `MG_PLAN_PATH` to a plan copy with a changed dependency line, `MG_ID_MAP_PATH` to an id map copy) (stale evidence and wording notes, declared amendment missing, Python value formatting, two internal-error cases) in tests/ledger_cpp/cases/validate/*.cmake
- [X] T017 [US2] Register `governance.r6_ledger_cpp_validate_diff` (TIMEOUT 600) with `mg_ledger_diff_command` and a literal `add_test` in tests/ledger_cpp/CMakeLists.txt; confirm it fails before T018-T020
- [X] T018 [US2] Implement the plan parser, round blocks, declared total and Round 4/6 amendments (id map) in tools/ledger/ledger.cpp
- [X] T019 [US2] Implement validate: id rules, per-feature rules, predecessors, fake pass, evidence hashes, source revision existence and ancestry with the batched git prefetch, current feature, dependency rules in tools/ledger/validate.h and tools/ledger/validate.cpp
- [X] T020 [US2] Implement the round-2 rules (manifests, spec completeness, unchecked items, clarification marker, stale evidence, wording notes with `git show`/`hash-object` and the FR/SC id set) and the cp1252 stdout encoding in tools/ledger/validate.cpp and tools/ledger/main.cpp until every case is SAME

## Phase 5: User Story 3 - A harness that proves equivalence for later commands (P2)

**Independent test**: `governance.r6_ledger_cpp_negative`

- [X] T021 [US3] Write tests/ledger_cpp/negative.cmake (harness with `PERTURB_CPP` must fail naming the case and first line; roundtrip of compact JSON must report DIFFERENT; `mg_ledger` unknown command, no command, wrong argument count exit 2; invalid-JSON ledger exit 1 and file unchanged; portability text scan of tools/ledger, cmake/MidiGenesisLedger.cmake and tests/ledger_cpp for `windows.h`, `objbase.h`, `comdef.h`, `cmd /c`, `cmd.exe`, `powershell`) plus tests/ledger_cpp/cases/perturb/*.cmake and tests/ledger_cpp/fixtures/compact.json; register `governance.r6_ledger_cpp_negative` (TIMEOUT 300); confirm it fails before the harness and tool handle it
- [X] T022 [US3] Fix any harness or tool gap the negative test exposes (tests/ledger_cpp/ledger_diff.cmake, tools/ledger/main.cpp)

## Phase 6: Polish and evidence

- [X] T023 Re-run `cmake --preset windows-msvc`; test-count check `ctest --preset windows-msvc-release -N -R "^(governance\.r6_ledger_cpp_roundtrip|governance\.r6_ledger_cpp_validate_diff|governance\.r6_ledger_cpp_negative)"` prints Total Tests: 3
- [X] T024 Run the named tests in windows-msvc-release (below normal, -j 8); core-release build and tests skipped in the slot (B6, the gate covers them)
- [ ] T025 Write the evidence under .autonomy/evidence/MG-837/: ledger-diff.md (harness report of all cases plus round-trip hashes and the measured cold and warm `mg_ledger validate` time for SC-004) and a run record with command, exit code, log sha256 and revision
- [ ] T026 Merge main (committed at once), Release build and the full Release ctest (`ctest --preset windows-msvc-release -j 8`), rerun load-related timeouts alone, record both counts in the evidence
- [ ] T027 Checklist count 0 (`grep -c "\- \[ \]" specs/837-mg-837-mg-ledger-library-validate-and-the-byte-for-byte/checklists/*.md`) and the P9 final report

## Dependencies

Setup (T001-T002) → Foundational (T003-T009; T003-T007 in parallel) → US1 (T010-T012) → US2 (T013-T020) → US3
(T021-T022, needs the harness of US2) → Polish (T023-T027). The case files T014-T016 are disjoint and parallel.

## Implementation strategy

MVP is US1 (exact round trip), then validate equivalence (US2), then the harness negative proof (US3). Commit WIP
after each phase.
