# Implementation Plan: A missing reply is shown incomplete after a restart, and nothing is resent (MG-3386)

**Branch**: `feat/spec-ahead-9` (spec ahead) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`cellStates` (the one reader of a run's cell states) checks the reply file of each `replied` or `held` last attempt
whose record has `reply_sha256`: absent gives `incomplete` / `factory.reply_missing`, a different sha256 or an
unreadable file gives `incomplete` / `factory.reply_differs`. The run's open count and the watch's "needs a person"
rule include `incomplete`. The work list already sends only cells with no attempt, so a restarted run sends nothing
for them; a test proves it with the scripted mock.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core (src/ai/factory); Qt-free
**Storage**: the run folder (record.json, reply.txt per attempt); read only
**Testing**: CTest; tests/core_standalone/factory_run_check.cpp (`core.factory_run`) with the scripted mock route
**Target Platform**: Windows x64 (record), Linux and macOS CI
**Project Type**: library code under the factory CLI and the studio's factory page
**Performance Goals**: one read and one sha256 of each replied attempt's reply per status read (replies are small)
**Constraints**: no send, no write in status; byte-identical status when every reply file is present
**Scale/Scope**: about 1.5 h

## Constitution Check

- Qt-free core: the change is in mg_core. Pass.
- No resend, no silent switch: unchanged; the new state only adds a reason to rerun by hand. Pass.
- Platform: no platform code. Pass.
- Goldens: none change (status output changes only for folders with a missing or changed reply).

## Design

| Piece | File | Change |
|------|------|--------|
| Reply check | src/ai/factory/factory_run.cpp `cellStates` (~400) | after the record is read and the `sending`/recovery rules: when state is `replied` or `held` and the record has `reply_sha256`, read `attempt-N/reply.txt`; absent → `incomplete`, code `factory.reply_missing`; read error or sha differs → `incomplete`, `factory.reply_differs`; class `incomplete`; next action "the reply file is missing; factory rerun --cell N makes a new attempt" (or "... changed; ...") |
| Open count | same, end of run (~832) | `incomplete` counts open; the message lists "pending, uncertain, refused, failed or incomplete" |
| Needs a person | src/ai/factory/factory_watch.cpp `needsPerson` (~91) | add `incomplete` |
| State list | include/midigenesis/ai/factory.h (~271) | the comment names `incomplete` |
| Work list | same (~574-584) | unchanged (cells with an attempt are never sent by `run`) |
| Studio page | src/gui/factory_ask_view.cpp (~266) | unchanged: it shows the state and code strings it reads |

## Tests

- `core.factory_run`: new cases `reply_missing` (deleted reply: incomplete, run not done; planted fault "completed"),
  `reply_differs`, `reply_present` (stays replied), `reopen_no_send` (one uncertain, one incomplete, one replied cell;
  `runFactory` again with the scripted mock counts 0 sends, attempts unchanged, run `incomplete`, exit 3; planted
  fault "resend").
- Existing: `core.factory_cells`, `core.factory_watch`, `core.factory_interleave`, `cli.factory_cells`,
  `cli.factory_status_live`, `backlog.mg3031.ac01_attempt_take_links`.

CTest regex: `^(core\.factory_run|core\.factory_cells|core\.factory_watch|core\.factory_interleave|cli\.factory_cells|cli\.factory_status_live|backlog\.mg3031\.ac01_attempt_take_links)$`

Planted faults: "completed" (a deleted reply still read as replied) and "resend" (any send on the reopened folder).

## Complexity Tracking

About 1.5 h; no split.
