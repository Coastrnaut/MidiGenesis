# Implementation Plan: An approved change is never shown as waiting after a stop

**Branch**: `feat/mg-2901-approval-known-after-a-stop` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/2901-mg-2901-additions-mg-561-pcps/spec.md`

## Summary

A reader in the workspace layer lists which drafts the song's versions took, from what each version already records. The composer
session corrects its saved rows with it when a song is opened; `studio proposals` uses it for proposals without an accepted record.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: the Qt-free core; Qt Widgets for the composer session only

**Storage**: read only: committed versions, their events and decisions. No new record, table or schema version

**Testing**: CTest: a core program with the memory store, and a window test with a song folder, offscreen, with a stop after each stored write

**Target Platform**: Windows x64 (record platform), Linux, macOS

**Project Type**: desktop app with command line

**Performance Goals**: one pass over the events when a session is opened or the proposals are listed

**Constraints**: offline; no request; reading writes nothing; songs of older programs stay readable

**Scale/Scope**: 3 kinds of session rows, 3 ways to accept a proposal, 1 reader

## Constitution Check

- Platforms and the Qt-free core: the reader is in the core and links no Qt. Pass.
- Offline default, consent, budget: nothing is sent; no consent text changes. Pass.
- One durable song service, append-only history: nothing stored changes. Pass.
- Locks, private marks, approvals: no approval is added or skipped; a row can only lose its Approve and Reject. Pass.
- Spec Kit with checklists reviewed by an outside judge: boxes stay open until then. Pass.
- After the design: no violation, so no complexity table.

## Project Structure

### Documentation (this feature)

```text
specs/2901-mg-2901-additions-mg-561-pcps/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/decided-drafts.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/decided_drafts.h   # the reader and the correction of a session record
src/workspace/decided_drafts.cpp
src/gui/composer_session.cpp                     # uses it when a saved session is opened
src/cli/studio/studio_proposals.cpp              # uses it when proposals are listed
tests/core_standalone/decided_drafts_check.cpp
tests/gui/test_mg2901_approval_known_after_stop.cpp
```

**Structure Decision**: The reader sits beside the session record in the workspace layer, so the window and the command line share it.
