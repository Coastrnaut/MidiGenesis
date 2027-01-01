# Implementation Plan: The replay report compares the source commit

**Branch**: `feat/mg-4748-replay-source-commit` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4748-mg-4748-replay-compares-source-commit/spec.md`

**Note**: This template is filled in by the `/speckit-plan` command; its definition describes the execution workflow.

## Summary

`studio reproduce` reads the source commit stored with the replayed version (`WorkspaceService::revisionMetadata().build`) and
compares it with `thisToolchain()`. A pure function gives same, different or unknown with a reason; the report calls the build
the same only when the four build values and the commit agree. The existing `mgl::firstEventDifference` gives the first
difference, to which the command adds bar, beat and note names. The studio host adds the upgrade steps to its refusal.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new; mg_core (Qt-free), the studio command library, the persistent studio host (Qt SQL store)

**Storage**: reads the song's existing commit record; writes nothing; no new format

**Testing**: CTest programs in mg_core_tests (report, pure function) and mg_qt_tests (real song folders)

**Target Platform**: Windows x64 of record; Linux and macOS build the same source

**Project Type**: desktop application with command line tools

**Performance Goals**: one more record read per report; the difference is searched only when the hashes differ

**Constraints**: offline, read only, no path in any message, no recorded evidence or hash changed

**Scale/Scope**: one command, one refusal text

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- II Local-first, deterministic core: pass. The comparison is a pure function in mg_core; no Qt, no network.
- V and VI Honest verification, no unsupported claims: this feature removes an unsupported claim. Pass.
- VII Provenance and privacy: only commit names and event values are shown; no path. Pass.
- Durable composition: read only, no lock or approval touched. Pass.
- Workflow: test and plant per acceptance point, own spec folder. Pass.

Checked again after design: unchanged, no violation.

## Project Structure

### Documentation (this feature)

```text
specs/4748-mg-4748-replay-compares-source-commit/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/replay-report.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/core/build_provenance.h   compareSourceCommit
src/core/build_provenance.cpp
src/cli/studio/studio_reproduce.cpp           build answer, source_commit, first_difference, output schema
src/cli_ws/studio_host.cpp                    upgrade steps in the read-only refusal
docs/cli/README.md                            the text about the report
tests/core_standalone/replay_source_commit_check.cpp        new: AC-1, AC-2
tests/cli/studio/reproduce/test_mg4748_older_song.cpp       new: the upgrade words, followed on a real copy
tests/core_standalone/reproduce_identities_check.cpp        existing: expects unknown when this build is dirty or unnamed
tests/cli/studio/reproduce/test_mg3832_lineage.cpp          existing: the same
tests/cli/studio/reproduce/test_r6_studio_reproduce.cpp     existing: the same
tests/cli/CMakeLists.txt                      registration
tests/resources/generated/reference/cli/*     generated, last commit, from the built program
```

**Structure Decision**: The comparison sits beside `Toolchain`, whose value it reads. The report code stays in the one command
that makes the claim.

## Complexity Tracking

No violation.
