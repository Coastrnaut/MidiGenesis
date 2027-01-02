# Implementation Plan: Stop batch says whether the provider really stopped it (MG-4316)

**Branch**: `feat/mg-4316-stop-batch-truth` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4316-mg-4316-stop-batch-tells-the-truth/spec.md`

## Summary

A stop gets an answer: accepted, refused, not sent or not known, with a reason. The sender closes a batch only when the provider has ended it, and the provider's own description says whether a stop was begun.
The page keeps for each batch the account that sent it, in the person's settings, and gives that account's key to the batch route for Stop and Get results. The two reasons for an unknown cost get codes of
their own, so that Compose and the Create page can name them.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), Qt 6

**Primary Dependencies**: none new

**Storage**: one optional field in the batch record of a song; one small entry per open batch in the person's settings, removed when the batch is closed

**Testing**: CTest: tests/core_standalone/batch_route_check.cpp, tests/qt/test_claude_batch_route.cpp, tests/gui/test_batch_stop.cpp, tests/gui/test_batch_resume.cpp, tests/gui/test_mg4286_every_page_account.cpp,
tests/unit/test_budget.cpp, tests/gui/test_mg4280_compose_limits.cpp

**Target Platform**: Windows x64 (record), Linux and macOS (development)

**Project Type**: desktop studio over a Qt-free core

**Performance Goals**: none; at most one cancel, one status question and one read of the results per batch and press

**Constraints**: mg_core stays Qt-free; the submitted batch body doesn't change; older records keep their bytes; no account in the song's folder

**Scale/Scope**: 8 source files, 7 test files, 1 guide page

## Constitution Check

- II, offline core: the rule lives in the Qt-free sender; the transport in Qt. PASS.
- III, safe integrations: no resend, no automatic repeat; the network rules judge every request as before. PASS.
- V, honest verification: a stand-in server on this computer; nothing real. PASS.
- VI, backward compatibility: a record without the new field reads and writes as before; an older program ignores the field and shows the batch as open. PASS.
- VII, privacy: no account and no key in the song's folder or in a log. PASS.
- Studio 2.0: the record is saved before the page says anything. PASS.

Checked again after the design: no change.

## Project Structure

### Documentation (this feature)

```text
specs/4316-mg-4316-stop-batch-tells-the-truth/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/stop-answers.md
└── checklists/requirements.md, stop-and-cost.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/batch_send.h, src/ai/provider/batch_send.cpp   answer of a stop; "a stop was begun" in the results reply; closing only when ended; the record's field
include/midigenesis/qt/claude_batch.h, src/qt/claude_batch.cpp        the cancel returns its answer; the begun stop is read from the description
src/gui/provider_studio.cpp, provider_studio.h                        the sentences; the account of a batch; one configuration per batch
src/gui/panels.cpp, panels.h                                          the key of a named account, without choosing it
include/midigenesis/qt/providersettings.h, src/qt/providersettings.cpp   the accounts of open batches
include/midigenesis/ai/budget.h, src/ai/keys/budget.cpp               two codes for the unknown cost
src/gui/mainwindow.cpp, src/gui/ai_song_flow.cpp                      the sentences for these codes
docs/guides/ai-composer.md; specs/3847-mg-3847-provider-batch-stop-button/amendments/001.md (new)
```

**Structure Decision**: no new module.

## Complexity Tracking

None.
