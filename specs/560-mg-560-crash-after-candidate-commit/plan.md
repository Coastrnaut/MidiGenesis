# Implementation Plan: MG-560 Crash after candidate commit

**Branch**: `worktree-agent-a1f399a845d2cfd9a` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Two durable candidate writes are attacked with the MG-558 harness. (A) Provider result: the dispatch helper gains
`receipt-committed` (statement hook blocks right AFTER the COMMIT statement of RequestJournal::recordReceipt ran, still
inside the call) and `receipt-returned` (after recordReceipt returned, before any view refresh). (B) Role candidate: a
new helper `fault_candidate_child` builds a guided MG-359 session (shared `fault_session_setup.h`: the 20-bar mode song
plus a locked Pad track and a locked note, plan approved, foundation done, bass@s01 running) and stores one scripted
bass_specialist result through MG-363 `storeIngestedCandidate`; it is killed before and after the COMMIT of every write
transaction of that store (counted in a dry run) and after it returned. `test_crash_after_candidate` reopens through the
studio and checks the result is available exactly once with the stored hashes, the studio's recovery summary names the
pending proposal, nothing asks to be retried, transport attempts stay 1, one charged request, no request created for
role candidates, and the inbox shows the candidate once the task waits for approval.

## Technical Context

**Language/Version**: C++20, MSVC
**Primary Dependencies**: MG-558 harness; mg_core request journal, MG-363 candidate store, MG-359 session service, MG-367
guided mode, MG-454 approval inbox; mg_workspace_qt statement hook; mg_gui StudioDocument
**Storage**: real SQLite song folders
**Testing**: `test_crash_after_candidate` (RUN_SERIAL, offscreen) + `fault_dispatch_child`, `fault_candidate_child`
**Constraints**: offline, scripted labelled mocks and fixtures, no Debug build, no product change expected

## Constitution Check

All pass, as MG-558 (offline, factory-only providers, real file and independent reopen, red log first, labelled
process-kill simulation, no secrets or personal paths in output).

## Project Structure

```text
tests/fault/fault_dispatch_child.cpp      # + receipt-committed, receipt-returned
tests/fault/fault_session_setup.h         # guided-session song shared with MG-561
tests/fault/fault_candidate_child.cpp     # count | kill <tx> <before|after> | returned
tests/fault/test_crash_after_candidate.cpp
tests/fault_injection.cmake               # + fault_candidate_child, test_crash_after_candidate
docs/round3/research/mg-560-crash-after-candidate-commit.md
```

Phase 0/1: [research.md](research.md), [data-model.md](data-model.md), [contracts/kill-points.md](contracts/kill-points.md),
[quickstart.md](quickstart.md). Post-design Constitution Check unchanged.
