# Implementation Plan: Gate on Ninja + sccache presets (MG-1202)

**Branch**: `feat/mg-1202-gate-ninja` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1202-mg-1202-gate-ninja-presets/spec.md`

## Summary

Chore C38 already maps the gate's configure/build/test/core-* steps to the Ninja presets under
`-DGATE_PRESET_FAMILY=windows-msvc-ninja` and keeps install/stage/cpack/zip-check on `windows-msvc`. MG-1202 finishes
the switch: (1) the gate manifest records a non-default family (`preset_family` after `kind`; default manifests
unchanged), resume refuses a family change, and a passing run writes `pins-digest.txt`; (2) a new standard-CMake script
`cmake/gate_family_parity.cmake` compares a VS run folder with a Ninja run folder of the same revision (per-test results
of every common test step, pins digests against each other and against the committed files, property-check and golden
tests passed in both); (3) `mg_repo_check gate-evidence` (governance.gate_evidence) accepts a recorded Ninja-family
manifest: its required-step command check and its `ctest -N` list matching read the Ninja preset names as the VS list
names, only when the manifest names `windows-msvc-ninja`, and refuse a Ninja manifest whose steps ran VS presets or an
unknown family; (4) docs: the Ninja gate command, the parity command, the "invoke from a checkout at the candidate
commit" rule and the G-R8-10 precondition, in docs/lab/engineering/process/regression-and-ci.md.

## Technical Context

**Language/Version**: CMake 3.25+ script mode (gate runner and parity script); C++20 (mg_repo_check gate-evidence)

**Primary Dependencies**: git (rev-parse, archive), `cmake -E tar`; no network, no Python

**Storage**: files in the gate run folder (`.autonomy/evidence/<feature>/<run id>/`): manifest.json, pins-digest.txt,
family-parity.txt

**Testing**: CTest script tests on planted repositories and planted run folders (no product build): new
`governance.gate_family_parity` and `governance.gate_preset_family_manifest`; extended `mg_repo_check gate-evidence`
self-test (governance.gate_evidence_negative / repo_check self-tests); existing gate tests unchanged and passing

**Target Platform**: Windows x64 (gate of record); scripts stay portable (the Linux/macOS CI run the governance tests)

**Project Type**: build tooling (gate runner)

**Performance Goals**: parity over ~2300 tests and ~1600 pinned files in under 2 minutes; pins digest at gate end in
under 30 s

**Constraints**: default-family manifests keep the run-gates.ps1 keys and order (governance.r6_gate_workflow_manifest_equal);
no new -DGATE_* option (governance.gate_unknown_option); Qt-free core untouched; never reads out/r6-holdout

**Scale/Scope**: 3 files changed (gate.cmake, gate_evidence.cpp, regression-and-ci.md), 1 new script, 2 new test scripts,
CTest registrations and disposition rows

## Constitution Check

- I Native toolchains: Windows stays the platform of record; the Ninja family is MSVC inside the developer environment
  (msvc_env.cmake), same compiler and flags as the VS family. The parity script is the evidence that Windows outputs are
  unchanged. PASS.
- II Deterministic core: no product source changes. PASS.
- V Test-first, evidence-backed: every requirement has a planted CTest; the gate of record and the parity run are the
  lead's evidence. PASS.
- VI Honest quality: the parity report states when the VS side's pins digest comes from committed content (older run
  folder) rather than a post-run digest. PASS.
- VII Provenance: run folders stay append-only; the parity report is written beside the Ninja run. PASS.
- Tooling rule (C++ and CMake only): CMake script + C++ change, no Python. PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1202-mg-1202-gate-ninja-presets/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   ├── manifest-preset-family.md
│   └── family-parity-cli.md
└── tasks.md
```

### Source Code (repository root)

```text
cmake/gate.cmake                               # preset_family key, resume family check, pins-digest.txt
cmake/gate_family_parity.cmake                 # NEW: VS vs Ninja run-folder parity
tools/repo_check/checks/gate_evidence.cpp      # Ninja-family manifests accepted (strict), planted cases
tests/r6/gate_workflow/family_parity_test.cmake         # NEW: governance.gate_family_parity
tests/r6/gate_workflow/preset_family_manifest_test.cmake # NEW: governance.gate_preset_family_manifest
tests/governance/CMakeLists.txt                # registrations
tests/governance/dispositions.json             # disposition rows for the two new tests
docs/lab/engineering/process/regression-and-ci.md       # Ninja gate section
```

**Structure Decision**: the comparison is its own script (not a gate action) because it reads two finished run folders
and has its own `PARITY_*` options; gate.cmake keeps only what a single run must record.

## Complexity Tracking

None.
