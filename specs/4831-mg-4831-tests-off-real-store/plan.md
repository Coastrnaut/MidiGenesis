# Implementation Plan: Tests keep their made-up keys out of the computer's real key store

**Branch**: `feat/mg-4831-tests-off-real-store` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4831-mg-4831-tests-off-real-store/spec.md`

## Summary

Five tests get the Windows store over MG-4741's stand-in for the Windows calls (T003). The practice run in `test_real_validation_connect` gets
a store in memory (T004). The five tests of the real program (the three `cli.r6_studio_keys*`, `backlog.mg_4535.ac02` and
`cli.r6_studio_catalog_sufficiency`) use its test key store, which macOS and Linux already have and Windows gets now; it takes only made-up keys. One small program checks the two real Windows
stores; a CMake script starts it only in the gate and in CI. A CMake check keeps every other test source away from the real store.
Contract: [contracts/test-key-store.md](contracts/test-key-store.md).

## Technical Context

**Language/Version**: C++20 (MSVC; GCC and Clang on the development platforms), CMake 3.25

**Primary Dependencies**: `ai::KeyVault`, `qt::WindowsCredentialApi` and the guard (MG-4741), `KeyVault::stored` (MG-4683)

**Storage**: memory; a folder beside the test's key-ring record; for one test the Windows Credential Manager below a test name

**Testing**: CTest

**Target Platform**: Windows x64; Linux and macOS as development platforms

**Project Type**: command line program, test programs, build files

**Performance Goals**: none; the real-store test has 120 s, its clean-up 60 s

**Constraints**: no person's key can be reached or written to a file; MG-4741's guard unchanged; Qt-free core

**Scale/Scope**: 3 product files, 8 test sources, 1 new test program, 2 new CMake scripts

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Pass: the Windows store is still checked on Windows; the test store is the same on every platform |
| II Local-first, deterministic core | Pass: no network; core untouched |
| III Modular engines | Pass: the test store stays in the command-line host, behind the `KeyVault` port |
| IV Verified MIDI | Not touched |
| V Proportionate, honest verification | Pass: a skip is reported as a skip; the spec says what is not shown |
| VI No unsupported claims | Pass: memory stores prove the rules, only the gate's test proves the Windows calls |
| VII Provenance, privacy | Pass: a real key can't enter the test store; made-up keys only |

Re-checked after the design: no change, no violation to justify.

## Project Structure

```text
src/qt/credentials.cpp, include/midigenesis/qt/credentials.h   the closed default store of a test run (FR-015)
src/cli_ws/studio_host.cpp                     the test key store on every platform; who gets which store
cmake/gate.cmake                               marks the gate's own steps (MG_GATE_RUN)
tests/qt/real_store/windows_real_store_check.cpp   new: the one test of the real Windows stores, and its clean-up
tests/qt/real_store/real_store.cmake           new: registers both, label real_credential_store
tests/qt/real_store/run_in_gate_only.cmake     new: starts the program only in the gate and in CI
tests/cmake/tests_off_real_store_test.cmake    new: build.tests_off_real_store
tests/tools/real_validation.{h,cpp}            practice runs use a store in memory
tests/cli/studio/keys/keys_cli_check.cpp       reads the test folder on Windows too; new cases for the switch and the key rule
tests/qt/test_credentials.cpp, test_credentials_multikey.cpp, test_ai_account.cpp, test_real_validation_connect.cpp
tests/gui/test_provider_panel.cpp, tests/ai/multikey/multikey_redaction_check.cpp
tests/qt/CMakeLists.txt, tests/ai/multikey/multikey.cmake, tests/windows_only.cmake, serial_locks_b.cmake   locks and reasons
```

**Structure Decision**: the real-store program has a folder of its own, so the check can name one file that may call Windows.

## Design

**Which store the program opens** (`openKeyRing`): a valid test name prefix always leads to `openTestKeyRing`, which never opens the
person's store or record. It wants `MG_NO_LIVE_CALLS=1`, then a test record. The person's branch is unchanged.

**The default store**: `makePlatformCredentialStore()` returns, in a test run, a store of the platform's type over nothing. So a window or service
that was given no store can't reach the real one either (FR-015). A second test hook puts a stand-in where the real store would be, so the test and its
plant never touch the real one.

**The one way to the real Windows store below a test name**: `MIDIGENESIS_KEYRING_TEST_REAL_STORE=<the test's folder>`, read only inside
`openTestKeyRing`, thus only after the prefix was accepted. The real-store test sets it for the programs it starts.

**Gate and CI only**: the registered command is `cmake -P run_in_gate_only.cmake`. Without `MG_GATE_RUN=1` or `GITHUB_ACTIONS=true` it
prints `SKIPPED` and starts nothing. CTest reports a skip. The label is for finding the test; the script is what enforces.

**Clean-up**: names are `MidiGenesis/test/real-store/<process>-<start time>-<random>/...`. The clean-up lists this folder of names and
deletes those whose process has ended. It runs as a CTest clean-up fixture (also after a kill or timeout) and at the start of the test.

## Complexity Tracking

None.
