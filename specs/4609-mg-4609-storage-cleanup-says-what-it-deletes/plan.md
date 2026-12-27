# Implementation Plan: Storage cleanup says what it deletes

**Branch**: `spec/t1-privacy-b` | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

## Summary

Correct four sentences in docs/guides/professional.md (and any repeat found by the T001 search), add one Qt-free test that runs a
cleanup and reads the guide, and hold the dialog sentence for the owner. Cleanup's code does not change.

## Technical Context

**Language/Version**: Markdown; C++20 for the test (Qt-free)

**Primary Dependencies**: `WorkspaceService::cleanupCandidates` (src/workspace/service.cpp:1614-1660), `previewCleanup`
(src/workspace/storage_budget.cpp:200-223, include/midigenesis/workspace/storage_budget.h:151-156); the existing check
tests/core_standalone/workspace_storage_budget_check.cpp registered at tests/workspace_alternatives.cmake:89

**Storage**: none new

**Testing**: one new check in mg_core_tests, `core.workspace_cleanup_text_matches`, with a compile definition for the source folder

**Constraints**: guides are plain Markdown outside Sphinx/MyST; no `manual/` read; dialog text waits for the owner

**Scale/Scope**: under 1 hour

## Design

- Guide: the four replacements in spec Clarifications; the partly-merged paragraph (:1119-1120) stays.
- Test: build a scratch workspace with two assistant candidates on draft branches, a named version and a checkpoint; preview and run
  cleanup of one candidate; check its version, branch and content-only blob are gone; check the named version and the checkpointed
  branch are refused with their reasons; then read docs/guides/professional.md and require the new sentences and the absence of the
  two old phrases.
- Dialog: src/gui/storage_dialog.cpp:95 only after the owner's yes.

## Constitution Check

- Text describes the product as it is (working rule). Pass.
- Docs rule: no Sphinx, no `manual/`. Pass.
- UI text through the owner. Pass.

## Project Structure

```text
docs/guides/professional.md                                   # four sentences
tests/core_standalone/workspace_cleanup_text_check.cpp (new)  # FR-005
tests/workspace_alternatives.cmake                            # register it
src/gui/storage_dialog.cpp                                    # only after the owner's yes
```

## Complexity Tracking

None.
