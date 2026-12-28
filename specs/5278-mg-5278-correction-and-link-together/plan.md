# Implementation Plan: A correction and its link are stored together

**Branch**: `platform/macos-arm64` | **Date**: 2026-12-28 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5278-mg-5278-correction-and-link-together/spec.md`

## Summary

The candidate store gets an optional extra write inside its own commit. The correction uses it for its link. Asking for a
correction first looks for the open request of the same wish. A candidate with the same notes is looked at before it is refused:
if it is an unlinked correction, it gets its link.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: none new
**Storage**: the song's store; no new kind of record, no schema change
**Testing**: a core check with the memory store's existing failure hooks; one case in the panel's window test
**Target Platform**: Windows x64, Linux x64, macOS arm64
**Project Type**: desktop program with a Qt-free core
**Performance Goals**: no extra commit; one read of the event list more per request
**Constraints**: same records, content and order in the normal case (FR-007); files of other builders stay untouched
**Scale/Scope**: two program files, their two headers, one new test file, one case in an existing one

## Constitution Check

| Principle | Holds because |
|---|---|
| I Native toolchains, Windows byte-identical | the normal case stores the same bytes; no platform code |
| II Offline core without Qt | core code only; the window isn't changed |
| III Separate modules | the store knows nothing of corrections, it only calls the extra write |
| IV Verified correctness | each write fails once in turn, with the store's own hook |
| V, VI Honest verification | red first on the unchanged program; no planted fault |
| VII Privacy | no network, no provider, no key |

No violation. Checked again after the design: the same.

## Project Structure

```text
include/midigenesis/orchestration/candidate_store.h     CandidateStoreOptions: the optional extra write
src/orchestration/candidates/candidate_store.cpp        called in the commit of record and "stored" event
include/midigenesis/orchestration/inline_correction.h   what the two functions promise now
src/orchestration/inline_correction.cpp                 the repair
tests/core_standalone/mg5278_correction_link_check.cpp  new: core.mg5278_correction_link
tests/composer_review.cmake                             registers it beside core.inline_correction
tests/gui/test_inline_correction_panel.cpp              one case: a failed write, then the button again
```

`composer_session.cpp`, `provider_budget.cpp`, `api_verb_route.cpp`, `provider_studio.cpp`, `factory_run.cpp` and `ws_cli.cpp`
aren't needed.

## Complexity Tracking

Nothing to justify.
