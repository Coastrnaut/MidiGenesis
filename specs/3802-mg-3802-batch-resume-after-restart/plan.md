# Implementation Plan: Resume a submitted batch after a restart

**Branch**: `feat/g-privacy-2` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/3802-mg-3802-batch-resume-after-restart/spec.md`

## Summary

The batch record of MG-1330 gets everything a later session needs except the request text. A small store in the workspace
library keeps one file per record in the song's folder. The batch sender takes records back: a submitted one becomes an open
batch, a saved one becomes uncertain. The provider window follows the song that is open.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new; the durable writer of MG-1025

**Storage**: `<song folder>/batches/<record name>.json`, one JSON file per batch, schema `mg.ai.batch/2`

**Testing**: QtTest through CTest with a server on 127.0.0.1

**Target Platform**: Windows x64 (record); Linux and macOS development

**Project Type**: desktop application and libraries

**Performance Goals**: none beyond the open of a song staying as it is; a record is under 64 KiB

**Constraints**: opening contacts nothing; nothing is ever sent from a record; the core stays free of Qt and network

**Scale/Scope**: up to 100 requests in a batch, up to 1000 records read in one song folder

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Pass: C++ and CMake only |
| II Offline, deterministic core | Pass: the store and the sender have no network; opening a song contacts nothing |
| III Optional integrations | Pass: consent, key, limits and address are checked again before results are read |
| IV Verified MIDI correctness | Not touched: no music, table, version or migration of the song database changes |
| V Honest verification | Pass: a stand-in is named as such; both points have planted faults |
| VII Provenance and privacy | Pass: records hold names, hashes and amounts, never text, keys or paths |

After Phase 1: unchanged.

## Project Structure

```text
specs/3802-mg-3802-batch-resume-after-restart/
  spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, analysis.md
  contracts/batch-records.md, checklists/requirements.md, checklists/durability.md
include/midigenesis/ai/batch_send.h, src/ai/provider/batch_send.cpp     the fuller record, read it back, resume
include/midigenesis/workspace/batch_store.h, src/workspace/batch_store.cpp   the files (new)
src/gui/provider_studio.h, .cpp                                         follow the song, show open and uncertain batches
src/gui/mainwindow.cpp                                                  tells the window which song is open
docs/guides/privacy-security.md                                         what is kept and where
tests/gui/test_batch_resume.cpp                                         AC-1 and AC-2 (new)
```

**Structure Decision**: files beside the song database, not a table in it. The reasons are in research.md, R1.
