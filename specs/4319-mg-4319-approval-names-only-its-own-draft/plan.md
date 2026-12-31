# Implementation Plan: An approval names only the draft that belongs to it

**Branch**: `feat/mg-4319-4448-no-answer-lost` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4319-mg-4319-approval-names-only-its-own-draft/spec.md`

## Summary

One rule decides everywhere whether a stored draft stands for a change: role, summary and music. An entry that fails it is dropped before the new
draft is stored, so a change without its own draft always counts as not saved. `edited` compares the music when a version is read.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: Qt 6 Widgets (window), Qt-free workspace library

**Storage**: the song's workspace; no new field in the session record, no migration

**Testing**: CTest, Qt offscreen, scripted model marked as mock | **Target Platform**: Windows, Linux, macOS

**Project Type**: desktop application and command line

**Performance Goals**: `edited` reads two stored versions only when the hashes differ | **Constraints**: nothing is sent

**Scale/Scope**: four source files, three test files, one page of docs

## Constitution Check

| Principle | Result |
|---|---|
| Qt-free core | The comparison for `edited` is in the workspace library, without Qt. |
| Offline default, no resend | Nothing is sent or sent again. |
| Durable work | An answer that isn't stored is said to be not stored, and is stored at the next save. |
| Truthful provenance | A version names its own draft or none; `edited` is left out when it can't be known. |

No violation. The check after the design gives the same result.

## Design

- **The rule** (`sameChange` in src/gui/composer_session.cpp): a record without a role passes; otherwise role and summary must be equal. The music is
  compared with `ws::sameMusic`, which leaves out locks and the song's copy of the plan text.
- **Saving the session** (`persist`): every waiting change is looked at, also when the song has moved on. A draft that doesn't pass is dropped from the
  list first. Then the new one is stored on the version that the run was made from. If that fails, or that version isn't known, the change has no
  draft, so `waitingUnstored` counts it by id as before and the close asks (MG-4399).
- **During the run** (`keepAnswerNow`, MG-4749): the older entry is dropped before the new draft is stored.
- **Approve** (`approveRow`): asks for the change's own draft; when there is none it saves the session once and asks again; when there is still
  none the approval names none.
- **Locks**: on the version of the run a lock set since still makes a new draft (MG-4147). When the song has moved on, the same music is enough.
- **`edited`** (`WorkspaceService::revisionMetadata`): equal hashes mean no; otherwise both versions are read and their music is compared.
  `RevisionMetadata::editedKnown` is false when one can't be read, and the command line leaves the field out.

## Project Structure

```text
specs/4319-mg-4319-approval-names-only-its-own-draft/
  spec.md  plan.md  research.md  data-model.md  quickstart.md  contracts/edited.md  tasks.md  checklists/

src/gui/composer_session.cpp
src/workspace/service.cpp
include/midigenesis/workspace/service.h
src/cli/studio/studio_branch.cpp
docs/cli/README.md
tests/gui/test_mg4147_approval_draft.cpp
tests/core_standalone/workspace_revision_metadata_check.cpp
tests/qt/CMakeLists.txt
```

**Structure Decision**: the tests extend MG-4147's file, because its prepared resumed run is what this feature needs. MG-4147's spec folder stays as it is.
