# Implementation Plan: Retire the ledger-family Python scripts, part B

**Branch**: `feat/mg-873-790-ledger-b-pipeline` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/873-mg-873-retire-the-ledger-family-python-scripts-part-b/spec.md`

## Summary

Run every differential driver once with the four part B scripts beside mg_ledger (parity logs, local evidence), record
expected-output fixtures for the bind and planted premerge cases, then delete the scripts and the Python comparison
paths of the drivers, switch printed hints and the baseline page header to mg_ledger, regenerate the baseline page and
the report fixtures that hash it, close the four temporary entries of `governance.r6_no_python_tooling` (and add the
names to its deleted-script docs rule), and update `scripts/README.md` and the engineering docs. The mg_ledger ports
themselves exist since MG-839/MG-840.

## Technical Context

**Language/Version**: C++20 (MSVC, no toolset pin), CMake 3.28 `cmake -P` drivers, CTest

**Primary Dependencies**: none new; `mg_ledger` and `mg_repo_check` (Qt-free tools under `tools/`)

**Storage**: tracked text fixtures under `tests/ledger_cpp/expected/bind/` and `tests/r6/process/expected/<driver>/`;
local parity logs under `.autonomy/evidence/MG-873/parity/` (gitignored)

**Testing**: CTest governance tests named in SC-004 plus the full Release suite (without
`governance.r6_holdout_sealed`)

**Target Platform**: Windows x64 (the drivers use only portable CMake commands)

**Project Type**: repository tooling

**Performance Goals**: no driver slower than before (the Python half of each comparison disappears)

**Constraints**: portable rule (standard C++20, CMake, CTest; no windows.h, COM, .NET, Win32, `cmd`, `powershell`);
Qt-free; offline; CTest names unchanged; historical records and committed renders unchanged

**Scale/Scope**: 4 scripts (1456 lines of Python), 6 drivers, 12 bind cases, about 40 planted premerge cases

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I Native Windows toolchain: presets unchanged, no new toolchain. PASS.
- II Offline deterministic core: no `src/` change; fixtures mask times, commit ids and paths, so they are
  deterministic. PASS.
- III Safe optional integrations: no provider, no network. PASS.
- IV MIDI correctness: not touched. PASS.
- V Test-first, evidence-backed: the differential run (both tools, all cases) precedes fixture recording and deletion;
  a one-byte fixture perturbation proves each converted driver fails on a change (SC-005). PASS.
- VI Honest claims: drivers keep their names but their header comments and the parity record say they compare with
  fixtures now; cases without fixtures are listed with reasons. PASS.
- VII Provenance and license: historical records, evidence manifests and the committed plan render keep their text;
  MIT unchanged. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/873-mg-873-retire-the-ledger-family-python-scripts-part-b/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/fixture-format.md
├── parity.md            # written during implement (FR-004)
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
scripts/                          # round6_bootstrap.py, speckit_feature.py, premerge_check.py, baseline_check.py deleted
scripts/README.md                 # names only experiments/
tools/ledger/baseline.cpp         # page header and STALE hint name mg_ledger
tools/ledger/round.cpp, round_amend6.cpp, premerge.cpp, bind.cpp   # printed hints and help text
tools/repo_check/checks/no_python_tooling.cpp                      # final guard state
tests/ledger_cpp/bind_diff.cmake  # fixtures instead of the Python side
tests/ledger_cpp/baseline_negative.cmake                           # PARITY mode removed
tests/ledger_cpp/expected/bind/   # new fixtures
tests/ledger_cpp/expected/reports/                                 # re-recorded (baseline page hash)
tests/r6/process/planted.cmake, premerge_freshness.cmake, merge_order.cmake, spec_frozen.cmake
tests/r6/process/expected/<driver>/                                # new fixtures
tests/governance/CMakeLists.txt, tests/ledger_cpp/CMakeLists.txt   # no -DPYTHON for premerge drivers
docs/lab/engineering/rounds/round2/baseline.md                     # regenerated
```

**Structure Decision**: no new program or command; the existing drivers gain a fixture mode (`-DRECORD=ON` writes,
default compares) and lose their Python mode.

## Phases

- Phase 0 (research.md): caller inventory, fixture normalization, what keeps names that look like the scripts.
- Phase 1 (data-model.md, contracts/fixture-format.md, quickstart.md): fixture format and the validation run.
- Implementation order: (1) differential run with Python, logs; (2) fixture mode and recording; (3) perturbation
  check; (4) delete scripts and Python paths; (5) hints, header, regenerated page, re-recorded report fixtures;
  (6) guard and docs; (7) test list diff, targeted then full ctest; (8) parity record.

## Complexity Tracking

None.
