# Implementation Plan: MG-2472 critique loop review

**Branch**: `feat/r7-g058-evaluation` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A read-only, Qt-free review unit over a song and the MG-374 loop records: missing context (`unmapped_cadence`),
constraint resolution (chosen, superseded, conflicts), rejected-round history and reopen of a stored patch, kept/unheard
round statuses, and false edits on intentional chromatic notes. MG-374 code and records are not edited.

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core (orchestration durable_critique records, state
IntentConstraint, mgl transaction JSON, workspace contentHash, theory scale lookup) · **Storage**: N/A (reads records and
bytes the caller passes) · **Testing**: `mg_core_tests mg2472_critique_review_check <ac>`: backlog.r8_199.ac01/ac02/ac07/
ac10/ac11 · **Target Platform**: Windows x64, Linux, macOS · **Project Type**: library · **Performance Goals**: linear in
notes and rounds · **Constraints**: read-only, offline, deterministic, Qt-free · **Scale/Scope**: up to 8 rounds, one song

## Constitution Check

I PASS; II offline deterministic core PASS; III additive unit PASS; IV no MIDI writes, reopen never applies PASS;
V five targeted tests with plants PASS; VI no quality claim PASS; VII PASS. Owner decision 325 PASS.

## Design decisions

- D1 `criticMissingContext(score)`: cadence bars = each section's startBar+bars (1-based last bar); without sections, the
  last bar from note ends; mapped when any chord event overlaps [barToTick(b-1), barToTick(b)).
- D2 `resolveIntentConstraints(list)`: walk in order; per kind (except Other) remember the current chosen index; a new one
  of the same kind replaces a soft current (superseded entry with replacedBy id) or, when current is hard, is recorded as a
  conflict (both stay chosen).
- D3 `rejectedRoundHistory(state)`, `reopenRejectedRound(state, round, bytes)`: hash check with
  `ws::contentHash(ws::BlobKind::Patch, bytes)`; `mgl::loadTransactionJson(bytes)`; returns {transaction, baseToken}.
- D4 `critiqueRoundStatuses(state)`: kept -> "kept", else "unheard".
- D5 `falseChromaticEdits(before, after, intentionalIds, chromaticism)`: scale pitch classes from the declared key
  (theory scale of Composition key; C major default); pitched tracks only; intentional = id listed, or out of key and
  chromaticism == "passing".

## Project Structure

```text
include/midigenesis/orchestration/critique_loop_review.h   (new)
src/orchestration/critique_loop_review.cpp                 (new)
tests/core_standalone/mg2472_critique_review_check.cpp      (new)
tests/core/CMakeLists.txt                                   (5 registrations)
```

## Complexity Tracking

None.
