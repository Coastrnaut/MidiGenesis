# Implementation Plan: Offline S5a local-Qwen critic command

**Branch**: `specs/r8-1187-1196` (spec folder `specs/1196-mg-1196-offline-s5a-local-qwen-critic-command`) | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

## Summary

Move the S5a system text, the facts-from-measurement step and the facts-text printer out of the test tool
`tests/tools/real_validation.cpp` into the Qt-free orchestration library next to `CriticFact`
(`include/midigenesis/orchestration/prompt_kit.h`), so the runner and the new commands share one source. Add two
commands to the studio critique family (`src/cli/studio/studio_critique.cpp`): `critique facts` (offline print) and
`critique s5a` (one loopback request to `local:qwen`, prompt written before sending, reply and hashes after).

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: orchestration library (`prompt_kit`), analysis (measurement), the existing local provider and consent record in the studio CLI

**Storage**: output folder given by `--out` (`prompt.json`, `reply.txt`, `hashes.json`)

**Testing**: `tests/cli/studio/critique/` (new cases), a loopback stand-in server already used by the local-provider tests, runner byte-identity check on dev fixtures

**Target Platform**: Windows x64 of record; Linux and macOS build the same code

**Project Type**: CLI command plus library move

**Performance Goals**: one request per run; facts print under 5 s per song on the dev fixtures

**Constraints**: core stays Qt-free; loopback only; 0 USD; no resend; no provider switch; runner output byte-identical

**Scale/Scope**: two commands, one shared helper, about 6 exit codes reused or added

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| Qt-free core | PASS | shared text and facts code go in orchestration, which links no Qt |
| Offline default and consent | PASS | loopback only, existing consent record, no fallback |
| Deterministic | PASS | facts output byte-identical for the same file and seed |
| Mocks never count as real | PASS | stand-in server only in tests |

## Project Structure

```text
include/midigenesis/orchestration/prompt_kit.h   (S5a system text, facts helpers declared)
src/orchestration/prompt_kit.cpp                 (moved helpers)
tests/tools/real_validation.cpp                  (uses the shared helpers; output unchanged)
src/cli/studio/studio_critique.cpp               (critique facts, critique s5a)
src/cli/studio/studio_core.cpp                   (local:qwen allowed only for critique s5a; exit-code rows)
docs/cli/README.md, exit-code catalog            (new rows)
tests/cli/studio/critique/                       (new cases)
```

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/critique-s5a.md](contracts/critique-s5a.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
