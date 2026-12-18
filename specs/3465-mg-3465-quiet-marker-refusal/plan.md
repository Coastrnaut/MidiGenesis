# Implementation Plan: The quiet marker stops gates, builds and tests

**Branch**: `feat/mg-3434-3465-tooling` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

`cmake/gate.cmake` refuses a run or prepare action while `<token dir>/QUIET` exists, before it takes gate.lock or
writes anything (FR-001..FR-004). `cmake/build_token.cmake` is unchanged (FR-005). A new test
`tests/r6/gate_workflow/quiet_test.cmake`, registered as `governance.gate_quiet` beside `governance.gate_unknown_option`,
runs a private gate copy with a private token folder (FR-006).

## Technical Context

**Language**: CMake 3.25 script | **Testing**: CTest | **Storage**: none
**Constraints**: standard CMake only (portable rule of gate.cmake); the test never touches the shared token folder or the repository's .autonomy
**Scale**: about 20 lines in gate.cmake, one test script | **Unknowns**: none

## Constitution Check

| Principle | Plan |
|---|---|
| I. Qt-free core | tooling only |
| V. Honest verification | the test proves refusal, no writes, and an unchanged pass without the marker |
| Tooling is C++/CMake | CMake only, no Python |

Gate: pass (re-checked after design: pass).

## Design

- In the token-dir block (`if(GATE_ACTION MATCHES "^(run|prepare|step)$" AND NOT GATE_TOKEN_DIR STREQUAL "OFF")`), once
  `_gate_tokdir` is known and before `file(LOCK ... gate.lock)`: when `GATE_ACTION` is run or prepare and
  `${_gate_tokdir}/QUIET` exists, read its first line (through `cmake -E cat`, as build_token.cmake does, since it may
  vanish) and `message(FATAL_ERROR "Gate refused: quiet stretch: <path> exists (<first line>); no gate, build or test starts while it exists. Delete it when the timing run ends, then start the gate again.")`.
- Order check: the run folder, gate.owner and steps all come after this block, so nothing is written (the test proves it).
- Test (`quiet_test.cmake`, pattern of unknown_option_test.cmake): temp git repo with copies of gate.cmake and
  msvc_flags_guard.cmake; token dir `${WORK}/tok`:
  1. QUIET with "timing E06, planted": run `-DGATE_ACTION=run -DGATE_FEATURE=MG-996 -DGATE_STEPS=pass-probe -DGATE_TOKEN_DIR=<tok>`:
     exit non-zero; message has the path and "timing E06, planted"; no `.autonomy/evidence/MG-996`; no `tok/gate.owner`.
  2. Same with `-DGATE_ACTION=prepare`: refused.
  3. Empty QUIET: refused, path named.
  4. `-DGATE_ACTION=step` with QUIET: the message has no "quiet stretch" (not refused by this rule).
  5. No QUIET: the pass-probe run exits 0 and writes its run folder.
  6. `-DGATE_TOKEN_DIR=OFF` with QUIET in tok: not refused by this rule.
  7. `-DGATE_ACTION=commands` with QUIET: exits 0 (dry, not refused).
  Prints "gate_quiet: OK (N checks)".

## Project Structure

```text
cmake/gate.cmake                              # refusal
tests/r6/gate_workflow/quiet_test.cmake       # NEW
tests/governance/CMakeLists.txt               # governance.gate_quiet
tests/gate_scope.cmake                        # gate_quiet in MG_GATE_GOVERNANCE (analysis A1)
```
