# Contract: pad and bass guard

- `std::vector<PadBassFinding> padBassFindings(const std::vector<Note>& notes, const TimeMap& tm, int startBar, int bars)`:
  notes sorted by start (ties by pitch); runs of equal pitch whose span (first start to last end) exceeds the ticks of
  the 4 bars from the run's start bar -> long_run; each window of 8 bars starting at bar k in [startBar, startBar+bars-8]
  with >= 2 starts and one pitch -> single_pitch_window. Sections shorter than 8 bars have no windows.
- `std::vector<Note> guardPadBassLine(std::vector<Note> notes, const Context& ctx, int startBar, int bars, int low, int high)`:
  split notes longer than 2 bars at 2-bar steps; in start order, a note whose pitch equals the run pitch while the run
  started at least 2 bars earlier takes the nearest other chord tone of the chord at its start inside [low, high]
  (else the nearest other scale pitch), and starts a new run. Unchanged when no finding.
