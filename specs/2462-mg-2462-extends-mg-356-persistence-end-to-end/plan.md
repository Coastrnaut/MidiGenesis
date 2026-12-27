# Implementation Plan: MG-2462 Extends MG-356 Persistence end-to-end

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

(1) `RequestJournal::availableProposals` (the list of results waiting for review) folds pending proposals whose
candidates came from the same retry chain: the key is the first attempt, found by following `JournalEntry::retryOf`
from the candidate's `attempt` (both already stored). A new `RequestJournal::reviewList` returns the folded entries and
the fold counts; `availableProposals` keeps its signature and returns the folded list. Nothing new is stored.
(2) A new Qt end-to-end test on a real SQLite file runs each MG-356 stage twice in the child (one ending with
`ws::gracefulShutdown`, one killed) and compares head, note sequence and pending queues after reopen (and Recover for
the killed run). (3) The same test decodes the head's notes with its own reader (independent of the service's score
API) and compares them with the acknowledged list the child printed.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (workspace); tests: mg_workspace_qt (SQLite adapter), Qt6::Test

**Storage**: existing workspace store; no schema, migration or stored field change

**Testing**: core check `tests/core_standalone/retry_fold_check.cpp` (in-memory store) for AC-1; Qt test
`tests/workspace_qt/test_workspace_persistence_equivalence.cpp` with the child `tests/tools/workspace_e2e_child.cpp`
(new optional third argument `graceful`) for AC-2/AC-3

**Target Platform**: Windows x64 (record), Linux, macOS

**Project Type**: desktop app library + tests

**Performance Goals**: folding reads at most one journal entry per hop, bounded by the chain length (a cycle guard of
64 hops; the store already refuses self-retries, src/workspace/store.cpp:1056)

**Constraints**: Qt-free core; no provider; reopen sends nothing (MG-356 kept)

**Scale/Scope**: ~3 h; split proposal in spec Notes

## Constitution Check

- I/II: C++ only, core stays Qt-free; the Qt test lives under tests/workspace_qt with the existing adapter. PASS
- III: extends the request journal in place. PASS
- IV: no score change; the independent reader only reads. PASS
- V: three named tests with planted cases; MG-356 test unchanged. PASS
- VI/VII: no metric; nothing about prompts or transcripts is read or compared. PASS
- Studio 2.0: every validated result stays persisted (folding is a view); no auto-resend on reopen. PASS

Post-design: PASS.

## Project Structure

```text
include/midigenesis/workspace/request_journal.h   # ReviewEntry, ReviewList, reviewList(); availableProposals folds
src/workspace/request_journal.cpp                  # chain-root resolution and folding
tests/core_standalone/retry_fold_check.cpp         # new, AC-1 (+ planted unfolded list)
tests/tools/workspace_e2e_child.cpp                # optional "graceful" ending; prints the acknowledged note list
tests/support/persistence_fingerprint.h            # pendingQueues() helper (pending proposals, decisions, queued tasks)
tests/support/independent_notes.h                  # new: decodes the head version's notes without WorkspaceService
tests/workspace_qt/test_workspace_persistence_equivalence.cpp  # new, AC-2 and AC-3
tests/workspace_saving.cmake                       # registers the three tests
```

## Test plan

- Feature regex: `^backlog\.r8_189\.ac0[1-3]$`
- Regression: `^core\.workspace_(recovery|journal_lifecycle)_standalone$|test_workspace_persistence_e2e|request_journal`
- Planted cases (each inside its test, must be rejected):
  - ac01 `unfolded`: the MG-356-as-passed list (one entry per pending proposal) shows two entries for one chain.
  - ac02 `one-ending`: comparing the killed run with itself reports "inadequate: one ending only"; a removed pending
    proposal in one run is reported as a mismatch.
  - ac03 `changed-note`: a copy of the file with one pitch changed in the stored version content under the same head id
    is detected by the independent reader.

## Complexity Tracking

None.
