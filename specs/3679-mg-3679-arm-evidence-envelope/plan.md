# Implementation Plan: Common arm evidence envelope, noise controls and study-status refusal (MG-3679)

**Branch**: `feat/mg-3679-arm-envelope` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3679-mg-3679-arm-evidence-envelope/spec.md`

## Summary

One Qt-free C++ module builds, hashes, checks and pools arm envelopes (`mg.arm.envelope/1`). The factory runner
(MG-3656) fills it from its run folder at the end of every invocation and refuses a study plan without its two hashes.
The experiment arm driver (MG-3651, a short Python script) writes a draft of the facts it holds and hands it to
`midigenesis envelope write`, which completes, checks, hashes and writes the envelope. `midigenesis envelope check
[--study]` and `midigenesis envelope pool` read envelopes for research.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang); Python 3 for the MG-3651 driver script only (owner amendment 2026-12-06)

**Primary Dependencies**: mg_core (json, sha256, platform::saveAtomic, BuildProvenance); none new

**Storage**: files in the arm folder: `envelope.json` (atomic replace)

**Testing**: Qt-free check program in mg_core_tests (`core.arm_envelope`), CLI cmake script test
(`cli.envelope`), the factory runner check (`core.factory_run`), the arm driver test (`core.experiment_arm`)

**Target Platform**: Windows x64 of record; Linux and macOS through the same code (no platform branches)

**Project Type**: library + CLI

**Performance Goals**: an envelope of 1000 cells is built and checked in well under a second

**Constraints**: Qt-free and network-free core; no new Python logic beyond writing the draft; `std::stable_sort` only

**Scale/Scope**: arms up to 1000 cells (the factory's pool limit) and 9999 cell numbers

## Constitution Check

- I. Native toolchains: plain C++20 in mg_core, no `_WIN32` branches. PASS.
- II. Offline, deterministic core: the module reads and writes files only; canonical JSON (sorted keys) makes the hash
  deterministic. PASS.
- III. Modular: the module lives in src/orchestration (mg_core); the factory runner (src/ai/factory, mg_core) and the CLI
  call it; Python calls the CLI. PASS.
- V. Honest verification: tests use planted envelopes, the mock route and the funk-002 dev fixture; skips are stated.
  PASS.
- VI. No unsupported claims: the envelope records facts and refusals; it scores nothing. PASS.
- VII. Provenance: the build provenance names no paths or user names. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3679-mg-3679-arm-evidence-envelope/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/envelope.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/arm_envelope.h   # entities, build, hash, check, study check, pool, controls
src/ai/arm_envelope.cpp
# (in src/ai, not src/orchestration: the factory runner in src/ai writes it, and orchestration already depends on ai)
src/cli/envelope_cli.cpp (+ .h)                    # midigenesis envelope write|check|pool
src/cli/main.cpp                                   # dispatch "envelope"
src/ai/factory/factory_run.cpp                     # study refusal at plan; envelope at the end of each invocation
include/midigenesis/ai/factory.h                   # RunOptions/planRun study hashes, programSha256
src/cli/factory_batch_cli.cpp                      # --protocol-sha256, --pin-lock-sha256
scripts/experiments/review/arm.py                  # draft + `midigenesis envelope write`; declared controls
tests/core_standalone/arm_envelope_check.cpp       # core.arm_envelope
tests/cli/envelope.cmake                           # cli.envelope
tests/core_standalone/factory_run_check.cpp        # envelope and study rows
scripts/experiments/review/tests/arm_test.py       # envelope and controls rows
```

**Structure Decision**: one Qt-free module in src/orchestration beside the other factory records (MG-3659), used by
both drivers through C++ (factory) or the CLI (Python driver).

## Shared paths

- The factory runner already has a purpose (study, pilot, smoke, dev, conformance); the study hashes join the pin in
  run.json, so a later invocation cannot drop them.
- `factory status` and `watch` are unchanged; the envelope is a new file beside run.json.

## Complexity Tracking

No constitution violations.
