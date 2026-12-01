# Implementation Plan: MG-498 Before/after note diff

**Branch**: `498-mg-498-before-after-note-diff` (worktree branch `worktree-agent-a32b142dbe05b8601`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free labelled note diff in `mg_core` (`include/midigenesis/orchestration/candidate_note_diff.h`,
`src/orchestration/candidate_note_diff.cpp`). `diffNotes(before, after, labels)` runs the existing MG-427
`roll::diffProposal` (stable-ID matching, overlay order) and turns every entry into a `LabelledNoteChange`: changed
fields in fixed order, shown track name, 1-based bar and beat from the side's meter map, symbol cue (+, x, ~, L prefix),
label and sentence with before -> after values; counts include unchanged notes. `candidateNoteDiff(song, candidate,
before = "")` loads the MG-363 candidate (hash-verified), its base version (`snapshotAt`) or a second candidate of the
same base. The undocked Qt `CandidateDiffPanel` draws the "before" song in a `LayeredRollWidget` with
`setProposalPreview` (no edit sink), a legend in words, the summary and a keyboard list that selects the shown note.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel only.

**Primary Dependencies**: MG-427 `roll::diffProposal`/`ProposalDiff` (overlay entries), MG-363 `loadCandidate`, MG-407
`LayeredRollWidget::setProposalPreview`, `TimeMap::positionAt`.

**Storage**: none (reads only). No migration.

**Testing**: `core.note_diff` (Qt-free, every preset): the independent fixture with literal expectations (6 changes,
3 unchanged, a meter change at bar 3, a locked note, a track move), identity and swap, out-of-range refusal; stored
candidates on the shared mode fixture (counts equal the record, pair vs an independent ID-keyed oracle, different-base
refusal, no writes). `test_candidate_diff_panel` (offscreen): names, summary, legend, overlay present, keyboard list
selects the note, edits refused, no writes.

**Constraints**: Qt-free core; no provider; no writes.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free deterministic core | Pass. |
| IV Verified correctness | Pass: independent exact-note fixture. |
| V Test-first | Pass: red log first. |
| VI Honest claims | Pass: comparison only, no quality statement. |
| VII Provenance | Pass: S881 registered. |
| Studio 2.0 noncolour cues | Pass: symbol + word label per change, legend in words. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/candidate_note_diff.h, src/orchestration/candidate_note_diff.cpp
src/gui/candidate_diff_panel.{h,cpp}
tests/core_standalone/note_diff_check.cpp, tests/candidate_comparison.cmake, tests/gui/test_candidate_diff_panel.cpp
docs/round3/research/mg-498-before-after-note-diff.md, docs/research/*, docs/round3/ux/capability-map.md
```

## Thread and transaction boundaries

`loadCandidate` and `snapshotAt` each use their own read transaction; the diff runs on in-memory copies. The panel
computes on the UI thread (one song pair; bounded by the roll scene limit).

## Complexity Tracking

None.
