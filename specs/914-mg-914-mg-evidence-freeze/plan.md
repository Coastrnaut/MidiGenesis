# Implementation Plan: `mg_evidence freeze check/write`

**Branch**: `feat/mg-913-916-corpus-runner-build` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/914-mg-914-mg-evidence-freeze/spec.md`

## Summary

Port freeze.py into tools/evidence: an entry model and parser (freeze.h/freeze.cpp), check and write with the add-only,
family, margin and power rules, the multiplicity registry regeneration and its deviation rule, and the result p-value
rules as a library function for MG-915. Two commands `freeze check` and `freeze write` register with one line in
commands.cpp. Tests: `evidence.r7_freeze` (cmake -P, planted roots, expectations pinned once from freeze.py, no Python) and
`governance.r7_freeze_parity` (live freeze.py: repository check, write on a copy, the planted roots).

## Technical Context

**Language/Version**: C++20; Python 3.12 only as the live oracle in the parity tests (freeze.py stays until MG-963)
**Primary Dependencies**: mg_evidence_lib (experiments.h readTextLf, entryTexts, canonjson Pretty writer, files.h),
mg_core (sha256, std::regex not needed beyond the field patterns), the MG-903 C++ entry sizing (mg_core analysis)
**Storage**: scripts/experiments/frozen.json, multiplicity_registry.json, docs/lab/round6/experiments-r6.md and the
claim-table rules under `--root`
**Testing**: evidence.r7_freeze, governance.r7_freeze_parity (tests/evidence/freeze/)
**Target Platform**: Windows x64; portable standard C++ (tooling-portable check)
**Project Type**: repository tooling command
**Performance Goals**: check of 66 entries well under a second
**Constraints**: links mg_core only, no Qt, no network, no process start; byte-identical files and messages
**Scale/Scope**: the experiments file (about 70 entries) and its registry

## Constitution Check

| principle | status |
|---|---|
| I Native toolchain | pass: C++/CMake; Python only as the oracle of the parity test |
| II Offline, deterministic | pass: no network, clock or draw; the power simulation uses MG-903's seeded Python RNG port |
| III-IV | n/a |
| V Test-first, evidence | pass: two named CTests with the O1 planted cases |
| VI Honest claims | pass: freeze.py's error-dialog side effect not ported (noted) |
| VII Provenance | pass: frozen text only; no outcome read |

Post-design re-check: unchanged (pass).

## Project Structure

```text
specs/914-mg-914-mg-evidence-freeze/  plan.md research.md data-model.md quickstart.md contracts/freeze-cli.md tasks.md equivalence.md
tools/evidence/freeze.h, freeze.cpp           # Entry, load, check, write, registry, result p rules
tools/evidence/freeze_commands.cpp            # freeze check / freeze write
tools/evidence/commands.h, commands.cpp       # one declaration, one line
tools/evidence/CMakeLists.txt                 # two source lines
docs/cli/schema/evidence-freeze.schema.json
tests/evidence/freeze/freeze.cmake, plant/    # evidence.r7_freeze, governance.r7_freeze_parity
tests/evidence/CMakeLists.txt                 # registrations (appended block)
```

**Structure Decision**: G6's own files in tools/evidence (freeze*), so G2's pack files and canonjson additions do not
collide; registration is one line each in commands.h/.cpp and two in CMakeLists.txt.

## Complexity Tracking

None.
