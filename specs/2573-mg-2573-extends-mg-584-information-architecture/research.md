# Research: MG-2573

## R1. How a panel moves
- Decision: rely on MG-597: the panel's own widget moves between its dock and the Panels tab, so typed values stay in it.
- Alternatives: copying values into a second widget (two sources for one value).

## R2. What the existing test covers
- `switchingKeepsSongSelectionTransport` covers the selected track, playing and a playhead that never goes back. Not
  covered: loop place, selected notes, unapplied values, page switches. This feature adds those.
