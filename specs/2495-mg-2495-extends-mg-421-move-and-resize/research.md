# Research

- **R1 Decision**: reuse `RollGesture::resizeEdge`. **Rationale**: it already snaps, refuses lengths below the minimum, stops at
  tick 0, checks locks and makes one edit. **Alternative**: a click mode on the note edges; rejected, the edges are a few
  pixels wide and hard to hit for the same people.
- **R2 Decision**: place the buttons in the corner of the editor tabs. **Rationale**: that row is already there, so the roll keeps
  its height. **Alternative**: a tool row above the roll (costs height), a context menu (two more clicks per step).
- **R3 Decision**: visible text "Start" and "End" with an arrow icon; the accessible name is "Start earlier" and so on.
- **R4 Finding**: the cancel test compares one start value; it now compares all note ids and the number of undo steps.
