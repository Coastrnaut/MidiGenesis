# Implementation Plan: MG-508 Selective acceptance

**Branch**: `worktree-agent-ac3a196cae6b5c601` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

New Qt-free module `orch/selective_acceptance.h` (mg_core):

- `previewSelection(service, target, candidate, candidateHash, AcceptanceSelection)` validates the selection (bars >= 1,
  ordered; candidate tracks exist), converts bars to ticks with the candidate's meter map, and calls MG-388
  `stagePromotion` with an MG-384 `MergeScope` (tracks, region, chords, sections). It then adds MG-508 dependency checks
  and returns a `SelectivePreview`: staged merge (exact proposed envelope), problems, `previewHash` (envelope content
  hash of the proposed version) and `diff` (MG-383 `diffEnvelopes(current, proposed)`). `ws.merge.nothing` becomes a
  `nothing` problem. Reads only.
- Problems: every merge conflict (`conflict`, incl. locked, missing_track, plan); `moved_outside` for a taken note whose
  candidate-side start is outside the region or whose candidate-side track is unselected (renumbered independent notes
  excluded; removals excluded); `chord_dependency` when chords are not selected, at least one note is taken and the
  candidate changed a chord (MG-383 diff base -> candidate) starting in the region; `nothing` when no change is taken.
- `acceptSelection(person, preview, confirmedHash, label)`: refuses unsafe (`cand.partial.unsafe`), mismatched or
  tampered previews (`cand.partial.preview`, the proposed envelope is re-hashed), then calls new
  `DocumentBridge::acceptPartial(...)`: kind `approval`, base token = the preview's target token (stale refused by the
  service), approve decision whose rationale names candidate, content hash, selection and preview hash, scope
  "partial <candidate>", provider label; MG-382 origin guard. Single parent (no merge parent).

Studio: the MG-507 `CandidateDecisionsPanel` gains a track list (checkable), from/to bar spin boxes, chords and sections
check boxes, Preview (Alt+P) and Accept part (Alt+A); the preview and problems are shown as text; acceptance needs a
bridge supplied by the studio (`setPersonBridge`).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets
**Primary Dependencies**: MG-384 selective merge, MG-388 stagePromotion/verifyCandidate, MG-383 version diff, document bridge
**Storage**: existing revisions/decisions/events; no migration
**Testing**: `core.selective_acceptance_standalone` (memory store, oracle), panel test extension, regressions MG-384/388/507
**Constraints**: core Qt/network-free; all commits through the bridge -> service compare-and-commit; edit-path row added
**Scale/Scope**: one candidate, one selection per call

## Constitution Check

| Principle | Status |
|---|---|
| II Local-first core | Pass |
| IV Locks | Pass: locked material is a conflict in preview and refused by the service at commit |
| V Test-first | Pass: red build first |
| VI Honest | Pass: exact preview hash enforced; unsafe patches refused, not applied with warnings |
| VII Privacy | Pass: ids, hashes, bar/track numbers only |
| Studio 2.0 | Pass: person-only acceptance, stale refusal, transactional, candidate retained |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/selective_acceptance.h, src/orchestration/selective_acceptance.cpp
include/midigenesis/workspace/document_bridge.h, src/workspace/document_bridge.cpp (acceptPartial)
tests/core_standalone/selective_acceptance_check.cpp, tests/candidate_decisions.cmake
src/gui/candidate_decisions_panel.{h,cpp}, tests/gui/test_candidate_decisions_panel.cpp
docs/round3/research/mg-508-selective-acceptance.md (S901, S902), docs/round3/architecture/edit-paths.md, docs/round3/ux/*
```

## Thread and transaction boundaries

Preview: read snapshots only (candidate verify, merge staging, base snapshot). Acceptance: one service write
transaction (version, approve decision, event) through the bridge on the store's thread.

## Fixture and oracle

Two tracks (Bass ids 2..9, Lead ids 11..18) over 8 bars and 8 chords; person edit v2; candidate (role arranger) changes
Bass bars 1, 2, 5, moves Lead's bar-3 note to bar 7, changes chord 5, adds a Pad track with a note in bar 2; the person
then edits Lead bar 4. Oracle: current score with exactly the selected changes applied by hand. Counters (max sequence,
events, decisions, blobs, main token) prove "nothing written".

## Complexity Tracking

| Choice | Why | Simpler alternative rejected |
|---|---|---|
| New bridge method | Approval with a partial-origin decision in one transaction | commitEnvelope (no decision); promote (adds merge parent) |
