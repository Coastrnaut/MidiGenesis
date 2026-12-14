# Implementation Plan: "Use variant" refuses a stale variant and adopts only what the variant changed

**Branch**: `feat/mg-3575-3579-protect-writes` | **Date**: 2026-12-14 | **Spec**: [spec.md](spec.md)

## Summary

The Variations panel remembers the song version its variations were made from. "Use selected" refuses when the song moved on, refuses a candidate that is not a version of the song, and otherwise adopts only the changed parts' notes as one checked change through the song's approval path.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (Qt-free) for `edit::adoptVariant`; Qt Widgets for the panel
**Storage**: none new
**Testing**: variant cases in `selection_scope_check` (`core.selection_scope`); changed cases in `tests/gui/test_studio.cpp`; written, not run
**Target Platform**: Windows x64, Linux, macOS; no platform code
**Project Type**: desktop studio plus core library
**Performance Goals**: one pass over the notes of both songs and one scoped check per use
**Constraints**: candidates are never changed; no provider calls
**Scale/Scope**: one function in the MG-3575 file pair, one panel class

## Constitution Check

- II Offline, deterministic: pure comparison; no clock, no network. Pass.
- III Modular: the adoption rule is Qt-free beside the selection proposals. Pass.
- V Tests: written and compiled, run at the gate after MG-3570..3584. Pass with that note.
- Studio 2.0: one validated commit through the single approval path, stale revision refused. Pass.

Checked again after the design: no change.

## Project Structure

```text
include/midigenesis/generators/scoped_write.h   + adoptVariant
src/generators/scoped_write.cpp                 + adoptVariant
src/gui/panels.h, panels.cpp                    VariationBrowser: base token, Status useCandidate, status label
tests/core_standalone/selection_scope_check.cpp + variant cases
tests/gui/test_studio.cpp                       variationsAndDashboard, makeVariationsAction
```

## Design

1. **adoptVariant(base, baseToken, variant)** (FR-003..005). `variant.other_song` when the track id lists differ. Changed tracks: those whose note lists differ. `variant.unchanged` when none. The result is the base with, on each changed track, the variant's notes; notes that are not in the base get new ids from the base (so they never collide with ids elsewhere). Scope: changed tracks ascending, [0, one past the last onset of both songs). `makeScopedProposal` refuses lock changes (`regen.lock_violation`).
2. **Panel** (FR-001, FR-002, FR-006, FR-007). `setCandidates` stores `doc->revisionToken()`. `useCandidate` returns Status: `variant.unknown` for a bad row, `variant.stale` when the token differs (or approve reports `ws.service.stale`), then adoptVariant, then `approve(result, token, "Use variant <id>")`. The text goes to the label `variationStatus`.
