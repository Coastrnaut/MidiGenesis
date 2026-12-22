# Implementation Plan: Correct the MG-375 benefit claim in the role tool sets (MG-2220)

**Branch**: `feat/r7-g131-roles` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2220-mg-2220-rs-023-residual-src-orchestration-role-tools-cpp-3-still-say/spec.md`

## Summary

Rewrite the two-line comment at the top of `src/orchestration/roles/role_tools.cpp` so it states only what MG-375
measured (harness validated, tool calls recorded, extra token cost; no quality benefit measured), and add a file-reading
CTest check `backlog.cap_0579.ac01` that refuses the phrase "measured a benefit" (any case) under `src/` and `include/`,
with a planted-fault companion `backlog.cap_0579.ac01_planted` that proves the check rejects the old sentence.

## Technical Context

**Language/Version**: C++20 comment edit; CMake 3.25 script for the check

**Primary Dependencies**: CMake only (`file(GLOB_RECURSE)`, `file(STRINGS)`, `string(TOLOWER)`)

**Storage**: none; the planted run writes one file under the build tree's temporary folder

**Testing**: CTest, two tests registered in `tests/governance/CMakeLists.txt`

**Target Platform**: Windows x64 of record; the script is platform-neutral (Linux and macOS CI run it too)

**Project Type**: desktop application plus Qt-free core library

**Performance Goals**: the check reads every file under src/ and include/ in under 30 seconds

**Constraints**: no product behaviour change; the role tool set document and its golden stay byte-identical; keep the
role_tools.cpp edit to lines 3-4 (slot 7 edits the same file elsewhere)

**Scale/Scope**: 1 comment, 1 script, 2 tests

## Constitution Check

- I Native toolchains: CMake script, no new language. PASS.
- II Offline deterministic core: comment only; mg_core unchanged and Qt-free. PASS.
- V Proportionate verification: one direct check plus one planted fault. PASS.
- VI No unsupported claims: the feature removes an unsupported claim and adds none. PASS.
- Tooling rule (C++/CMake only, `cmake_minimum_required(VERSION 3.25)` first line): PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2220-mg-2220-rs-023-residual-src-orchestration-role-tools-cpp-3-still-say/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/claim-check.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/orchestration/roles/role_tools.cpp        # lines 3-4: corrected comment
tests/governance/claims/no_benefit_claim.cmake # new: the claim check (ROOT, DIRS, optional PLANT)
tests/governance/CMakeLists.txt                # registers backlog.cap_0579.ac01 and backlog.cap_0579.ac01_planted
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # rows only if the core filter drops the new tests
```

**Structure Decision**: the check lives with the other governance scripts; it is product-facing by name (`backlog.*`)
so the gate's product step runs it.

## Complexity Tracking

None.
