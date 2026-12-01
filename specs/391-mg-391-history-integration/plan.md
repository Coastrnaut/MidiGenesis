# Implementation Plan: MG-391 History integration

**Branch**: `worktree-agent-aff07b9121ee7c764` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

The phase gate is two test suites; no product code changes are planned (fixes only if the gate finds defects).

1. `tests/core_standalone/workspace_history_integration_check.cpp` (Qt-free, memory store), 200 seeds x 30 steps of
   random operations drawn from: person edit on main; edit on an alternative; alternative from a random observed version;
   version comparison (diff of a version with itself is empty; parent vs child differs exactly when the content hash
   differs); merge of an alternative into main (conflicts resolved keeping current; remaining lock conflicts must refuse
   the commit); undo and redo on main; restore of a random observed version; assistant candidate saved (attempts to
   change the locked note must be refused) and either accepted, promoted to an alternative or staged and accepted; stale
   attempts with an outdated token on every commit path (manual commit, merge, promotion acceptance, restore, approval);
   lock bypass attempt by a manual edit of the locked note; restart (service reopened on the same store; heads, undo
   states, names and history identical); version naming; explicit cleanup of eligible candidates (tracked as removed).
   Invariants after every step: every observed version not explicitly removed loads with its original content hash; the
   graph check with content is clean; the locked note, when present on main, keeps its pitch and lock; every stale and
   bypass attempt is refused with the store unchanged (sequence, event and decision counts, blob stats).
2. `tests/workspace_qt/test_history_integration.cpp` (SQLite files): a deterministic scenario with every operation,
   closing and reopening the database between steps (restart), a stale approval prepared before a restart and committed
   after a later change (refused), and an archive export/import whose history description equals the source's.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Testing**: `core.workspace_history_integration_standalone`, `test_history_integration`
**Constraints**: public operations only (service, bridge, merge/conflict, restore, promotion, storage, archive)

## Constitution Check

| Principle | Status |
|---|---|
| V Test-first | Pass: the gate is the test |
| VI Honest | Pass: automated evidence only; no human study (not applicable by owner decision) |
| Studio 2.0 | Pass: checks no history loss, stale refusal and locks across all paths |

## Project Structure

```text
tests/core_standalone/workspace_history_integration_check.cpp, tests/workspace_alternatives.cmake
tests/workspace_qt/test_history_integration.cpp, tests/workspace_saving.cmake
docs/round3/research/mg-391-history-integration.md (sources S870..S874 reused; no new source)
```
