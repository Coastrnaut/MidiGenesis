# Implementation Plan: The two-clean-builds comparison stays a manual CI job (policy check)

**Branch**: `feat/g-tooling-checks` (ledger MG-3064) | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3064-mg-3064-additions-mg-1012-eng/spec.md`

## Summary

One read-only CMake script, `cmake/repro_policy.cmake`, checks the rules FR-002..FR-008 on a repository root, and one
CTest test, `build.repro_dispatch_policy` (script `tests/cmake/repro_policy_test.cmake`), runs it on the real tree and on
twelve planted copies. No workflow, build flag or product file changes.

## Technical Context

**Language/Version**: CMake 3.25 script mode | **Primary Dependencies**: none (cmake -P only)
**Storage**: none; planted copies under the test's scratch folder
**Testing**: CTest `build.repro_dispatch_policy` (PASS_REGULAR_EXPRESSION `repro_dispatch_policy_test: OK`)
**Target Platform**: Windows x64 of record; runs unchanged on Linux and macOS CI | **Project Type**: repository tooling
**Performance Goals**: under 60 s (13 runs of a text check)
**Constraints**: reads only; no compiler, no network, no Python, no download; workflows unchanged
**Scale/Scope**: about 150 lines of check, 120 lines of test

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: CMake only, Windows outputs byte-identical (no flag change) |
| II Local-first, offline, deterministic | Pass: text reads only |
| III, IV | n/a |
| V Proportionate, honest verification | Pass: each rule has a planted fault; the 2-4 h comparison itself stays manual and is reported open |
| VI Honest claims | Pass: the missing equal-manifest record is named as open, not claimed |
| VII Provenance, privacy, licence | Pass: no data leaves the machine |

Post-design re-check: unchanged (pass).

## Design

1. The check reads `.github/workflows/windows-ci.yml`, every other `.github/workflows/*.yml`,
   `cmake/MidiGenesisCompilerFlags.cmake` and every `*.cmake` and `CMakeLists.txt` under `tests/`.
2. Comment text (a `#` at the start of a line or after a space, to the end of the line) is dropped before any rule is applied, so a comment never breaks or satisfies a rule.
3. The job block is the text from the line `  repro-release:` up to the next line that starts with exactly two spaces
   and a non-space character (the next job) or the end of the file. Everything outside it is "the rest of windows-ci".
4. Rules and reasons: see [contracts/repro-policy.md](contracts/repro-policy.md). Every broken rule prints one
   `repro_policy: FAIL <reason>: <text>` line; at the end one FATAL_ERROR when any failed, else
   `repro_policy: OK (11 rules)`. A missing input file is a FATAL_ERROR `repro_policy: cannot read <file>`.
5. The test copies the read files into `WORK/<case>/` (keeping relative paths), replaces one text per case with
   `string(REPLACE)` and checks that the replacement happened, runs the check with `execute_process`, and asserts the
   exit code is non-zero and the output holds `FAIL <reason>` for exactly the planted reason. The real tree must pass.

## Project Structure

```text
cmake/repro_policy.cmake                 # new: the check
tests/cmake/repro_policy_test.cmake      # new: real tree + 12 planted copies
tests/build.cmake                        # + build.repro_dispatch_policy beside build.repro_manifest
tests/governance/gate_core_step/core-step-dropped-tests.tsv   # + one row (same as build.repro_manifest)
```

FR-006 allows the new files: `repro_policy.cmake` names the manifest tool only inside its rules, and the test file is
under `tests/cmake/`; the check therefore allows exactly `tests/cmake/repro_manifest_test.cmake`,
`tests/cmake/repro_policy_test.cmake` and `tests/build.cmake` to name `repro_manifest.cmake`.

**Structure Decision**: one script and one test, beside the MG-1012 manifest tool and its test.

## Complexity Tracking

None.
