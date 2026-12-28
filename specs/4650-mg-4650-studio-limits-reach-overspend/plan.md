# Implementation Plan: The person's spending limits reach the song's stored spending

**Branch**: `feat/mg-4650-limits-reach-stored-period` | **Date**: 2026-12-28 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/4650-mg-4650-studio-limits-reach-overspend/spec.md`
**Base**: feat/mg-5239-paid-client 69dca78e4a (ae55's spending branch; MG-5239/5268 change how answers are booked, not where
limits are checked).

## Summary

Each studio window keeps its own record-only budget period in the song's provider ledger (MG-833), and the person's limits are
checked only by the window's own count, which starts at zero after a restart. This feature adds one more check to the ledger's
reservation, in the same write transaction: the person's limits against the song's total in all studio periods since the start of
the song's count (FR-014: the newest Start a new count by its place in the record, else the newest of a renewal and the kept
first-check moment), for the same way (Claude or a local model) as the window's count. A window with the song open read-only
sends nothing paid (FR-017). A read that fails is an error, so nothing is sent; it
is never a total of zero. Attempt and audit rows name the provider profile id beside the kind.

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang on Linux and macOS)
**Primary Dependencies**: mg_core workspace ledger (Qt-free), mg_qt provider factory, mg_gui main window; no new dependency
**Storage**: the song's workspace store (SQLite through the existing store interface); no schema change
**Testing**: mg_core_tests (`budget_limits_check`, new cases) and mg_studio_tests (a new offscreen window test), CTest
**Target Platform**: Windows x64 of record; Linux and macOS builds unchanged
**Project Type**: desktop application with a Qt-free core
**Performance Goals**: one reservation reads the song's studio periods once; a song with 1,000 earlier windows still reserves in
well under a second (measured in the core test with 1,000 planted periods)
**Constraints**: no provider calls in tests; no schema change; no resend; requests that cost nothing go as today
**Scale/Scope**: about 6 source files, 2 test files, one guide paragraph

## Constitution Check

- **II. Local-first, offline, deterministic core**: the new check lives in mg_core (no Qt, no network). PASS.
- **III. Safe optional integrations**: nothing is sent by this feature; a refusal or an unreadable ledger sends nothing. PASS.
- **V. Proportionate, honest verification**: red-first core and window tests, plants written as patches. PASS.
- **VI. No unsupported claims**: the guide's sentence about restarts becomes true for songs with a workspace and names the limit
  for songs without one and for test batches. PASS.
- **VII. Privacy**: the profile id is the nonsecret MG-483 id (a hash of kind, address and model); no key or path. PASS.
- **Studio 2.0 durable rules**: budget reserved durably before a send; no auto resend. PASS.

## Project Structure

### Documentation (this feature)

```text
specs/4650-mg-4650-studio-limits-reach-overspend/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/song-span-check.md
├── checklists/
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/workspace/provider_budget.h   SongSpan (new), ReservationRequest::span, BudgetBinding::span, codes
src/workspace/provider_budget.cpp                 span admission inside reserve()/check(); decorator maps the new codes
include/midigenesis/ai/budget.h, src/ai/keys/budget.cpp   limitReachedText: no "open the studio again" advice
src/gui/mainwindow.cpp                            enterInSongRecord/applySessionRecord: span from the person's limits; profile id
docs/guides/ai-composer.md                        restart sentence, known limits
tests/core_standalone/budget_limits_check.cpp     core cases (span)
tests/orchestration/CMakeLists.txt                their CTest names
tests/gui/test_mg4650_song_limits.cpp             window cases (restart, two windows, unreadable)
tests/qt/CMakeLists.txt                           their CTest names
src/qt/provider_factory.cpp, include/midigenesis/qt/provider_factory.h   the span bound only for a paid destination (research R6)
```

**Structure Decision**: the check is a ledger rule (one transaction with the reservation, FR-005), so it belongs in the Qt-free
ledger; the window only supplies the limits, the places and the way.

## Owner texts

New or changed sentences a person sees go to C:/GIT/MidiGenesis-tmp/closeout/words-ad7e-g12.md (when shown, words, before):

1. The song-span refusal (requests, tokens, cost), with and without a stored renewal.
2. The song-span refusal when an earlier attempt or this request has no known cost.
3. limitReachedText's earlier-cost sentence without "or open the studio again to start a new count".
4. The guide paragraph (docs/guides/ai-composer.md, "Cost and token view" and the known limits).
None of them is a privacy or consent text.

## Complexity Tracking

No constitution violation. One judgement recorded in research R3: the attempt's profile text becomes "<kind>:<profile id>" so
that the way can still be read from old and new rows.
