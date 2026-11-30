# Research: MG-408 Viewport coordinates

## R1 Number representation

- **Decision**: integer ticks, integer pixels, rational zoom num/den; floor/ceil integer division.
- **Rationale**: Floating point rounds most results, cannot represent many simple ratios exactly and loses absolute
  precision with magnitude (S425); a double pixels-per-tick factor drifts over long songs and makes inverse mapping
  approximate. Integer ratios make forward and inverse exact by construction.
- **Alternatives**: double scale (editors.cpp, `pxPerTick_ = 0.1`) - drift and non-exact inverse; fixed-point
  scale - still rounding of the factor itself.

## R2 Coordinate magnitude

- **Decision**: absolute pixels in int64, viewport-relative values clipped to the 64 px guard band before drawing.
- **Rationale**: QPainter raster coordinates beyond about ±2^15 are not guaranteed (S420); logical coordinates pass
  through window/viewport/world transforms (S424), so the roll hands only small viewport-relative integers to Qt.

## R3 Domain bound

- **Decision**: ticks 0..2^40; zoom num <= 2^16, den <= 2^24; saturate before multiplying.
- **Rationale**: 2^40 x 2^16 = 2^56 < 2^63, leaving headroom for scroll and extents; 2^40 ticks is about 290,000
  hours at 960 PPQ, 120 BPM.

## R4 Device pixel ratio

- **Decision**: mapping in device-independent pixels; QPainter applies the device pixel ratio at paint time.
- **Rationale**: Qt widget geometry and events are device-independent and the ratio may be fractional (1.25, 1.75)
  on Windows (S428). Keeping it out of the musical mapping keeps hit tests identical at any DPI.

## R5 Grid thinning

- **Decision**: walk bars left to right; when a bar is narrower than 2 px jump to the first bar starting at least
  2 px after the last drawn line (via `tickToBar` of `firstTickAtX`), keeping exact bar starts; omit beats narrower
  than 6 px; flag both.
- **Alternatives**: fixed stride (every 4th/16th bar) - misaligned under variable meter; drop the grid - loses
  orientation.
