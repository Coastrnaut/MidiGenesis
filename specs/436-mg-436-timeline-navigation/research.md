# Research: MG-436 Timeline navigation

Sources: S510, S511, S512, S514. Notes: docs/round3/research/timeline-navigation.md.

## Decision 1: Overview first, then zoom and fit

- **Decision**: open fitted to the whole song; one action fits a section or the selection; +/- zoom anchored.
- **Rationale**: S512 (bibliographic record of the overview-first taxonomy paper); S510 (Ableton 6.2: zoom to time
  selection, +/- zoom around the selection, step back).

## Decision 2: Overview strip with a window outline

- **Decision**: a strip mapping the whole song with section blocks and the visible window; click centres.
- **Rationale**: S510 (Ableton 6.1 Overview with outline of the visible part); S511 (overview+detail spatial
  separation). Linear mapping only - no distortion (focus+context rejected to keep exact ticks).

## Decision 3: Shared playhead and follow that yields to manual scroll

- **Decision**: one playhead model; follow pages; manual scroll suspends follow per view.
- **Rationale**: S510 (Ableton 6.2: Follow pauses while the user scrolls/edits).

## Decision 4: Model-owned viewport with a mirrored scroll bar

- **Decision**: the view keeps the MG-408 viewport and mirrors scrollX into a QScrollBar (range = clamped extent).
- **Rationale**: S514 (QAbstractScrollArea: subclasses set range/value/page step and paint the viewport); a
  full-song-sized widget would overflow int on long songs.

## Decision 5: Factor-2 zoom on the rational zoom

- **Decision**: halve the denominator or double the numerator (and inverse), staying within MG-408 bounds.
- **Rationale**: keeps zoom an exact rational with small terms; anchored by the existing `zoomedAt` contract.
