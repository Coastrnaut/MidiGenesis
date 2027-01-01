# Implementation Plan: A batch record that wasn't saved is named and saved later

**Branch**: `feat/mg-4948-batch-record-not-saved` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4948-mg-4948-batch-stop-names-save-failure/spec.md`

## Summary

`BatchSender` (`src/ai/provider/batch_send.cpp`) keeps the newest state of each record that it couldn't write and tries it again before every later step. The provider window names the record's file in its texts, tries it again whenever the song changes, and offers no batch before all records are saved.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: none new

**Storage**: `<song folder>/batches/<key>.json`, format unchanged (MG-3802, MG-3847)

**Testing**: CTest; `batch_route_check`, `test_batch_stop`, `test_batch_resume`

**Target Platform**: Windows x64; Linux and macOS build the same code

**Project Type**: desktop application with a Qt-free core

**Performance Goals**: nothing is written or read again when no record is unsaved

**Constraints**: `mg_core` never links Qt; the bytes of a record are unchanged

**Scale/Scope**: two source files with their headers, the batch store, one sentence of the guide

## Constitution Check

- I Native toolchains: no platform code. Pass.
- II Local-first, Qt-free core: the core part has no Qt. No new connection. Pass.
- III Providers, resend, budgets: trying a record again never contacts the provider and never books. A new batch is refused while a record is unsaved. Pass.
- IV MIDI: not touched. Pass.
- V Verification: tests with a stand-in on this computer, temporary folders, and planted faults P1 to P5. Pass.
- VI, VII: no claim about real models; no new data. Pass.
- After the design: unchanged. Pass.

## Project Structure

### Documentation (this feature)

```text
specs/4948-mg-4948-batch-stop-names-save-failure/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── contracts/unsaved-record.md
├── quickstart.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/batch_send.h              saveAgain, unsavedRecords, unsavedRecord, code batch.record_unsaved
src/ai/provider/batch_send.cpp                   keeps and tries unsaved records; refuses offer and send
include/midigenesis/workspace/batch_store.h      songFolderThere
src/workspace/batch_store.cpp                    songFolderThere
src/gui/provider_studio.cpp                      texts, new file for a deleted record, tries at each change
docs/guides/privacy-security.md                  one sentence
tests/core_standalone/batch_route_check.cpp      core rules
tests/gui/test_batch_stop.cpp                    texts and the refused offer
tests/gui/test_batch_resume.cpp                  real files, restart
```

**Structure Decision**: the rule lives beside the code that changes the record, so every user of `BatchSender` has it.

## Design

- **Keep** (FR-003): a private `keep(record)` writes a record. On failure the record goes into a map by its key; on success the key is taken out. A newer state replaces the older one. It is used after the provider's answer to a send, and when a batch is closed. The first record, before the send, is not kept: when it fails, nothing is sent (unchanged).
- **Try again** (FR-003, FR-005): `saveAgain()` writes each kept record once and returns whether none is left. `offer`, `send` and `close` call it first. It uses only the save function.
- **Refuse** (FR-004): `offer` and `send` refuse with `batch.record_unsaved` when `saveAgain()` leaves a record. An accepted offer isn't used up.
- **Result** (FR-001, FR-002): `BatchCollected::unsavedRecord` holds the record's key, or is empty. Stop and "Get the batch results" add the sentence of the contract.
- **Window** (FR-003, FR-004): `setSongFolder` runs at every change of the document. It tries again when no batch request is running. `batchStateText` names unsaved records. The destructor tries once more.
- **Place** (FR-007): `keepBatch` writes to the song of the record. When the file is gone and the song folder is there, it adds the file.

## Planted faults

| Plant | Change | Test that turns red |
|---|---|---|
| P1 | the window drops the note about the record, as today | `test_batch_stop`, `test_batch_resume` |
| P2 | a failed record isn't kept, as today | `batch_route_check`, `test_batch_stop` |
| P3 | an offer is made while a record is unsaved | `batch_route_check`, `test_batch_stop` |
| P4 | a change of the song doesn't try again | `test_batch_stop` |
| P5 | a deleted record file isn't written again | `test_batch_resume` |

## Order with other branches

MG-4562 (a failed write stops a run at once) has its own code and its own files. MG-4850 and MG-4852 change the window's close question, which this feature doesn't touch.

## Complexity Tracking

No violations.
