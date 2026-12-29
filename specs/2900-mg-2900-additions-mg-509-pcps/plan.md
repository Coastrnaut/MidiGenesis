# Implementation Plan: Restore works for every rejection

**Branch**: `feat/mg-2900-restore-every-rejection` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/2900-mg-2900-additions-mg-509-pcps/spec.md`

## Summary

One reader in the workspace layer folds every form of a rejection and of its withdrawal for each candidate version. The promotion
check of MG-4888, Candidate decisions, the inbox and the clean-up use it. The inbox and the composer session write the shared
rejection record from now on; older songs are read as they are.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: the Qt-free core; Qt Widgets for the composer session only

**Storage**: the song workspace's append-only events, candidate records (blobs) and branch checkpoints; no new table or schema version

**Testing**: CTest: core programs with the memory store and the file store, and window tests with the offscreen platform

**Target Platform**: Windows x64 (record platform), Linux, macOS

**Project Type**: desktop app with command line

**Performance Goals**: Candidate decisions reads all events once for a refresh, not once for each row

**Constraints**: offline; no request; older songs stay readable; no version or task changes on a restore

**Scale/Scope**: 4 places of rejection, 3 older forms, 1 reader

## Constitution Check

- Platforms and the Qt-free core: the reader and the inbox's writer live in the core and link no Qt. Pass.
- Offline default, consent, budget: nothing is sent; no consent text changes. Pass.
- One durable song service, append-only history: only records are added, in one transaction each. Pass.
- Locks, private marks, approvals: unchanged; Restore promotes nothing and only the person may use it. Pass.
- Spec Kit with checklists reviewed by an outside judge: boxes stay open until then. Pass.
- After the design: no violation, so no complexity table.

## Project Structure

### Documentation (this feature)

```text
specs/2900-mg-2900-additions-mg-509-pcps/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/rejection-records.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/storage_budget.h      # the reader's interface
src/workspace/storage_budget.cpp                    # the reader; promotion check and clean-up use it
include/midigenesis/orchestration/candidate_rejection.h
src/orchestration/candidates/candidate_rejection.cpp # dispositions from the reader; record for an open transaction
src/orchestration/guided_mode.cpp                   # the inbox's rejection writes both records
src/gui/composer_session.cpp                        # the three ways to reject a row
src/gui/candidate_decisions_panel.cpp               # one read for a refresh
src/gui/document.cpp                                # the accepted record follows the same reader
src/cli/studio/studio_proposals.cpp                 # the command line's state follows the same reader
tests/core_standalone/rejection_sources_check.cpp
tests/gui/test_mg2900_restore_every_rejection.cpp
```

**Structure Decision**: The reader sits in the workspace layer because the promotion check is there and must not depend on orchestration.
