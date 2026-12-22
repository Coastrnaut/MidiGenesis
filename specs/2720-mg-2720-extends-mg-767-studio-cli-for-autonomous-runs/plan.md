# Implementation Plan: Studio CLI entry point for the bounded revision loop

**Branch**: `feat/g-runs-export` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2720-mg-2720-extends-mg-767-studio-cli-for-autonomous-runs/spec.md`

## Summary

Add `studio auto revise` to the MG-767 `auto` group. The handler parses the plan, the located constraint (MG-682 shape),
the arm, the rounds and the optional brief; checks everything before writing; runs `mg::orch::runArm`; creates the draft
branch `auto/revise-N` from main; commits the arm's best project (the initial realisation when no round was accepted) as
one agent-patch version whose reason names the run, the arm and the record's sha256; and returns the record. The core
change is small: `ArmRecord` keeps the best project (not serialised, so the record JSON and the MG-682 golden output stay
byte-identical) and a `locatedConstraintFromJson` parser. Two CTest cases: `backlog.r8_447.ac01` (both arms, branch,
main unchanged, rerun identical, planted-out command fails) and `backlog.r8_447.ac02` (whole group command/exit matrix
with main head and history checked after every call, matrix compared with the group's catalog).

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake 3.25 scripts for tests

**Primary Dependencies**: mg_core (orchestration revision arms, MGL parser/compiler, workspace envelope), mg_studio_cli

**Storage**: the song workspace (draft branch `auto/revise-N`, one version)

**Testing**: CTest, `cmake -P` driver over `midigenesis_ws` and `midigenesis_studio_core`

**Target Platform**: Windows x64 (record), Linux, macOS

**Project Type**: CLI command in an existing command group

**Performance Goals**: a revise run with 8 rounds on a fixture song finishes in seconds (offline compile only)

**Constraints**: offline, 0 USD, no provider path; mg_core stays Qt-free and does not include CLI headers; existing outputs byte-identical

**Scale/Scope**: one new command, two struct additions in mg_core, one new test script with two modes

## Constitution Check

- I Native toolchains: no new tooling; CMake script test. PASS
- II Offline deterministic core: no provider, fixed seeds (seed base default 1000, MG-682), byte-identical rerun (FR-008). PASS
- III Modular engines: handler calls the public mg_core API only; dependency direction guard unchanged. PASS
- IV MIDI correctness: the committed song is the MGL compile/transaction result; span hash proves the rest untouched. PASS
- V Proportionate verification: feature tests plus the cli suite; planted fault (command removed) named. PASS
- VI Honest claims: result reports `improved` false and refusals as they are; no quality claim. PASS
- VII Provenance: the version's reason names the record sha256. PASS
- Studio 2.0: autonomous work on a draft branch only, never promotes (FR-007), atomic commit through the workspace service. PASS

## Project Structure

### Documentation (this feature)

```text
specs/2720-mg-2720-extends-mg-767-studio-cli-for-autonomous-runs/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/auto-revise.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/revision_arms.h   # ArmRecord::best (optional project), locatedConstraintFromJson
src/orchestration/revision_arms.cpp                 # keeps best; JSON parser of the constraint
src/cli/studio/studio_auto.cpp                      # cmdAutoRevise + registration row "auto revise"
tests/r6/autonomy/cli/auto_revise.cmake             # MODE ac01 | ac02
tests/r6/autonomy/cli/revise/                       # constraint fixtures (max_pitch, bad track, bad json)
tests/cli/CMakeLists.txt                            # backlog.r8_447.ac01/ac02
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # rows if the core filter drops them
tests/resources/generated/reference/interfaces/interface-index.json  # regenerated (new CLI command)
```

**Structure Decision**: extend the existing auto group file and the MG-682 module; a separate test script keeps the
passed MG-767 test script unchanged.

## Complexity Tracking

None.
