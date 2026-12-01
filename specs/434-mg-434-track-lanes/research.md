# Research: MG-434 Track lanes

Sources: S510, S427. Notes: docs/round3/research/track-lanes.md.

## Decision 1: One style function for roll and lanes

- **Decision**: lanes call MG-410 `trackStyle` with the track's layer entry; never a second palette.
- **Rationale**: colour must follow the stable track ID identically in both views; reusing the function makes
  equality structural, and the test compares against `makeRenderTheme().trackColor` (the roll's path).
- **Alternatives**: a timeline-specific palette (drift risk).

## Decision 2: Clips per section, density per column

- **Decision**: clip blocks are MG-432 clips; the thumbnail is an exact per-column sounding-note count.
- **Rationale**: S510 (Ableton 6.1) shows clips in per-track lanes; counts are exact and cheap with the MG-407 interval
  index, and avoid rendering miniature notes (which would be unreadable at overview zoom).
- **Alternatives**: miniature note rectangles (cost, illegible), start-count histograms (pads look empty).

## Decision 3: Text badges for state

- **Decision**: M, S, L badges and a description including "silent (another track is soloed)".
- **Rationale**: S427 (WCAG 2.2 SC 1.4.1): colour is never the only cue.

## Decision 4: Shared selection with a synchronizer

- **Decision**: one `SharedSelection` (view state) plus `syncActiveLayer` into the MG-409 layer model, which keeps its
  own rules (hidden layers cannot be active) and reports refusals.
- **Rationale**: Round 3 requires one shared selection model across views; the layer model remains the roll's
  authority for visibility/active rules.
- **Alternatives**: the timeline writes the layer model directly (two writers); merging selection into the layer model
  (mixes persisted view preferences with transient selection).
