# Implementation Plan: real_validation CLI checkpoint and resume (MG-1218)

**Branch**: `feat/mg-1215-1219-rv-cli` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

## Summary

`Checkpoint::load` also reads `checkpoint_backend` and the three loop events into its own maps; `makeCheckpoint`
writes the backend line on a new file and the run refuses a mismatch (exit 2). `runCliLoopCell` gets a loop
checkpoint step: key `loop:<key>#<ordinal>`; a saved answer with the same hash re-runs the recorded calls through the
handlers and returns the saved text; a dispatched-only loop returns `real.uncertain` with the wire event; otherwise
`loop_dispatch` is appended before the process and `loop_answer`/`loop_failed` after it (tool calls captured by a
handler wrapper). `--attempt N` is parsed in `parseBackend` (both backends) and recorded on the result records.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: existing `Checkpoint`/`ReplayProvider`, MG-1215 loop cell |
**Storage**: the run's checkpoint JSONL | **Testing**: tests/qt/test_real_validation_cli.cpp | **Constraints**: no
process for answered or uncertain loops; API checkpoint behaviour unchanged | **Scale**: ~150 lines

## Constitution Check

| Principle | Status |
|---|---|
| III Safe integrations (no automatic resend of uncertain requests) | Pass: uncertain loops never restarted |
| IV Durable state | Pass: one checkpoint unit per loop, torn lines ignored |
| VII Privacy | Pass: answers stay in the run's checkpoint (out/), as on the API backend |

## Project Structure

```text
tests/tools/real_validation.cpp
tests/qt/test_real_validation_cli.cpp
```
