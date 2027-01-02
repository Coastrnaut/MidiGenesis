# Implementation Plan: MG-2462 Extends MG-356 Persistence end-to-end

**Branch**: `feat/night-group-2` | **Date**: 2026-12-22, rewritten 2026-12-30 (AC-1 withdrawn) | **Spec**: [spec.md](spec.md)

## Summary

Tests only. The MG-356 child gets an optional third argument, `close` or `kill`. With it the child writes a checkpoint at the start, as the
studio does, and prints its acknowledged notes; `close` then ends with `ws::gracefulShutdown` and exit code 0. A new Qt test runs each of the 8
stages with both endings on two real SQLite files, opens both the same way and compares them (AC-2). It also reads the notes from the
file with a reader of its own and compares them with the child's list and with the notes written down in the test (AC-3).

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_workspace_qt (SQLite adapter), Qt6::Sql, Qt6::Test · **Storage**: unchanged ·
**Testing**: `tests/workspace_qt/test_workspace_persistence_equivalence.cpp` · **Target Platform**: Windows x64 (record), Linux, macOS ·
**Constraints**: no product change; no provider; opening sends nothing

## Constitution Check

- I/II: C++ only; the core stays Qt-free (the test lives under tests/workspace_qt). PASS
- V: two named tests, each with planted cases; the MG-356 test is unchanged. PASS
- VI/VII and Studio 2.0: no prompt or transcript is read; nothing is resent. PASS

## Project Structure

```text
tests/tools/workspace_e2e_child.cpp                            # optional ending; prints the acknowledged notes
tests/support/persistence_fingerprint.h                        # pendingQueues(): role, scope and status of what waits
tests/support/independent_notes.h                              # new: reads the head's notes with SQLite and JSON only
tests/workspace_qt/test_workspace_persistence_equivalence.cpp  # new: AC-2 and AC-3
tests/workspace_saving.cmake                                   # registers the tests
```

## Test plan

- Feature regex: `^backlog\.r8_189\.ac0[23]$`; regression: `test_workspace_persistence_e2e`.
- Planted cases, each inside its test: a run compared with itself is "inadequate: one ending only"; a waiting proposal rejected in one file is
  reported; one pitch changed in the stored song under the same head id is found by the reader.

## Complexity Tracking

None.
