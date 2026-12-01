# Research: MG-433 Section markers

Sources: S510, S513. Notes: docs/round3/research/section-markers.md.

## Decision 1: Markers are sections with lengths, derived from the score

- **Decision**: one marker per `Composition::sections` entry, drawn as a bar-range block with label, kind and length.
- **Rationale**: S510 (Ableton 6.4) shows named point locators that can be jumped to; musicians also need lengths,
  so MidiGenesis markers span the section's bars. Points alone cannot select a region.
- **Alternatives**: point locators (no length); markers stored separately from sections (second authority).

## Decision 2: Exact integer time

- **Decision**: microseconds = floor(sum(ticks_i x microsPerQuarter_i) / ppq) with checked 64-bit arithmetic.
- **Rationale**: tempo maps are integer microseconds per quarter (MIDI); summing doubles drifts on long songs; the
  canonical `TimeMap::tickToSeconds` returns double.
- **Alternatives**: `tickToSeconds` (double, drift); 128-bit integers (not portable on MSVC).

## Decision 3: One rectangle function for drawing and hitting

- **Decision**: `markerRect` is used by both the draw list and `markerAt`; overlap resolves to the later-starting
  marker, which is also drawn last.
- **Rationale**: "click selects the correct region" is only provable if hit geometry is the drawn geometry.

## Decision 4: Single-pointer and keyboard operation

- **Decision**: click selects a whole section; previous/next keys move between markers.
- **Rationale**: S513 (WCAG 2.2 SC 2.5.7) requires a non-dragging alternative; clicking a marker is a single-pointer
  action and keyboard navigation adds a pointer-free path.

## Decision 5: Draw list instead of direct QPainter code

- **Decision**: the timeline produces an MG-407 `roll::DrawList`; the Qt view executes it with `paintDrawList`.
- **Rationale**: Qt-free, testable with the recording oracle, same raster/accelerated path as the piano roll.
