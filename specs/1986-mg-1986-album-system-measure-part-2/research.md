# Research: MG-1986

- Decision: window = one bar before the boundary; window before = the bar before. Rationale: transitions are usually
  one bar long (fills, pickups, drops); one bar keeps the rule simple and testable. Alternatives: the MG-756 seam window
  option (carried row MG-1983 AC-1, not in scope here); two-bar windows (blur a one-bar drop).
- Decision: thinning by sounding tracks or onset count. Rationale: AC-2 wording ("fewer sounding tracks or lower onset
  density"); one bar each, so density = onset count. Alternative: notes-per-second (needs tempo; same ordering in one
  song).
- Decision: sweep needs at least three onsets in one direction lasting at least one beat on a pitched track's top line.
  Rationale: two notes are a step, not a run; AC-2 says "at least one beat". Alternative: scalar steps only (rejects
  arpeggio sweeps, which are common).
- Decision: ramp over beats with onsets (at least three), non-decreasing with a net rise, by mean velocity or onset
  count. Rationale: AC-2 "one-direction rise in velocity or density". Alternative: linear-fit slope (hides a drop).
- Decision: core-only API and JSON; no CLI. Rationale: the ledger item is the detectors; a command is separate work.
