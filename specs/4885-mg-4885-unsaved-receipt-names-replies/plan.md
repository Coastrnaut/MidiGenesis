# Implementation Plan: After a crash before the receipt, name the kept replies and the cost of a rerun

**Branch**: `feat/mg-1373-recovered-reply` (on top of MG-1373) | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4885-mg-4885-unsaved-receipt-names-replies/spec.md`

## Summary

A song that MG-1373 cannot adopt (no receipt, a refused receipt, an unsaved receipt) stays uncertain at its bound. Today its next
action only says "check the account, then factory rerun". One shared function builds the next action from the attempt folder: the
common sentence, the kept sentence naming each kept reply file (`reply.txt`, then `reply-N.txt` by number) when there is one, and the
next step with its cost. Recovery writes it and the list `kept_files` into the recovery note; status uses the same function for a
"sending" cell that no runner has taken yet. Outcome, code and spend do not change.

## Technical Context

**Language/Version**: C++20, CMake presets (MSVC primary; Linux and macOS dev platforms)

**Primary Dependencies**: mg_core only (src/ai/factory); no Qt, no network

**Storage**: files in the run folder: `cells/NNN/attempt-K/recovery.json` (one new field), `status.tsv` (next action text)

**Testing**: CTest `backlog.cap_0087.ac01_reconcile_dispatched_request_crash_r` (program `factory_reply_recovery_check`, part 4)

**Target Platform**: Windows x64 of record; Linux and macOS build the same sources

**Project Type**: desktop application with a CLI and a Qt-free core library

**Performance Goals**: no measurable change: at most a directory listing of one attempt folder per uncertain cell

**Constraints**: Qt-free core; nothing sent; record.json never rewritten; MGL/CHART goldens untouched

**Scale/Scope**: one function, two callers, one test part

## Constitution Check

- II Local-first, offline, deterministic core: the change is in mg_core, reads files only, sends nothing. PASS.
- V Proportionate, honest verification: one test part with a plant per acceptance point. PASS.
- VI Honest quality, no unsupported claims: the words say "may have been sent" and "is a new request and uses allowance again"; they name only files that
  exist. PASS.
- VII Provenance and privacy: the note names file names only, never reply text; no credential is read. PASS.
- Studio 2.0 rules (no automatic resend, no silent switch): unchanged; the words point to a person's `factory rerun`. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/4885-mg-4885-unsaved-receipt-names-replies/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/uncertain-next-action.md
└── tasks.md   (from /speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/ai/factory.h          # declare keptReplyFiles(dir) and uncertainNextAction(cell, kept)
src/ai/factory/factory_cells.cpp          # the two functions and the three default sentences (one place each)
src/ai/factory/factory_watch.cpp          # recoverSending: next_action and kept_files of a note that adopted nothing
src/ai/factory/factory_run.cpp            # cellStates: "sending" with no note and no live runner
tests/core_standalone/factory_reply_recovery_check.cpp   # part 4 (MG-4885)
```

**Structure Decision**: the existing factory module; no new file, target or test registration.

## Complexity Tracking

None.
