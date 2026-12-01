# Implementation Plan: MG-427 Proposal overlay

**Branch**: `worktree-agent-a63a7935fad8c7b7e` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free core (`include/midigenesis/pianoroll/proposal.h`, `src/pianoroll/proposal.cpp`):
`sceneFingerprint(const Scene&, const TimeMap*)` (FNV-1a 64 over track order/ID/lock/channel, every NoteItem field and
the time map), `diffProposal(const Composition& base, const Composition& candidate)` -> `Result<ProposalDiff>` built
from two `Scene`s (so the same validation and domain as the roll), entries sorted per FR-009, lock flags (FR-008);
`proposalSummary`, `proposalLines` (bar/beat via TimeMap, pitch via MG-416 keyLabel, length in beats/ticks, 500-line
display cap with "and N more"); `appendProposalOverlay(DrawList&, const ProposalDiff&, const LayerOrder&, const
Viewport&, const RenderTheme&)` adds Overlay-layer batches (added: Diagonal + Thick; removed: CrossHatch + Dashed;
changed old: no fill + Dashed; changed new: Dots + Thick) in the track colour, culled to the viewport, plus Label-layer
badges ("+", "x", "~", "L"); hidden layers are skipped. Overlay rectangles carry the note ID but live in the Overlay
layer, which `drawnNotes()`/`hitTest()` never consider.
Qt (`src/gui/pianoroll_raster.*`): `setProposalPreview(ProposalDiff, lines)`, `clearProposalPreview()`,
`hasProposalPreview()`, `proposalNotice()`; `setScene` compares `sceneFingerprint` of the new scene with the
preview's base and clears it with the stale notice when different (identical rebuild keeps it); the summary and capped
text are in the accessible description; no edit path is touched.

## Technical Context

**Language/Version**: C++20 MSVC /W4 /WX; Qt 6 Widgets.
**Primary Dependencies**: mg_core (score, pianoroll scene/drawlist/palette/keyboard labels).
**Storage**: none (preview is view state).
**Testing**: `core.pianoroll_proposal`: >= 500 random base/candidate pairs vs a brute-force map oracle; ordering;
lock marks; invalid inputs (duplicate IDs) refused; fingerprint changes for every single-field mutation (>= 1,000
random edits) and is equal for identical rebuilds; overlay commands only in Overlay/Label layers, culled, hidden
layers skipped, styles per kind with track colours; drawnNotes/hitTest unaffected; committed text fixture
`tests/fixtures/pianoroll/proposal_text.txt`; timing of a 100k x 100k diff reported (NFR-002).
`test_layered_roll_proposal`: widget shows the overlay, song bytes identical after 100 show/scroll/zoom/clear cycles,
overlay centres hit only current notes, stale clear with notice on changed scene, kept on identical scene, accessible
text contains the summary.
**Performance Goals**: diff of 2 x 100k notes < 1 s measured on this host.
**Constraints**: Qt-free core, no network, no persistence.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| IV MIDI correctness | Pass: diff over stable IDs, scene domain validation reused |
| V Test-first | Pass |
| VI Honest claims | Pass: performance measured, not assumed |
| Studio 2.0 human control | Pass: preview read-only; approval stays in the host/workspace path |

## Project Structure

```text
include/midigenesis/pianoroll/proposal.h, src/pianoroll/proposal.cpp       (new)
src/gui/pianoroll_raster.h/.cpp                                           (preview API, stale check)
tests/core_standalone/pianoroll_proposal_check.cpp, tests/fixtures/pianoroll/proposal_text.txt, tests/pianoroll.cmake
tests/gui/test_layered_roll_proposal.cpp
docs/round3/research/proposal-overlay.md; sources S662, S663
```

Artifacts: [research.md](research.md), [data-model.md](data-model.md), [contracts/proposal-contract.md](contracts/proposal-contract.md), [quickstart.md](quickstart.md).

## Complexity Tracking

None. Post-design re-check: all gates pass.
