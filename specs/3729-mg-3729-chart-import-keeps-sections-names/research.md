# Research: MG-3729

- R1 Markers: the chart export writes each SECTION's name as FF06 at its start (chart_expand.cpp), so markers on bar
  lines round-trip without a format change. Decision: markers drive section starts; no MARKER line is added.
- R2 (amended 2026-12-19 (b), superseding the first decision "move or merge"): moving starts to free bar lines broke
  the acceptance on 0 of 8 real songs (bass anticipations and ringing chords cross most section starts). Decision: the
  start stays at the marker; the crossing note stays in the earlier section's TAKE and rings into the next, which the
  expander allows in MAP charts (only the importer writes them), as chart-extract `--boundary-policy preserve` keeps
  crossing notes. Alternatives rejected: split the note (loses a note, breaks the note-exact round trip); move the
  start (breaks marker fidelity).
- R5 Markers past the last note (2026-12-19 (b)): the bars are extended to cover every marker tick, so a marker is
  never dropped; an export warning for that empty bar is accepted because the source has the bar.
- R3 Trailing bar: the export's end of track is the song end + 4 quarters (1920 ticks at PPQ 480, else 4*PPQ), and MAP
  events may lie up to 4*PPQ after the song end already (MG-3714). Decision: allow last-section TAKE notes in MAP charts
  to end inside that tail; the importer then needs no bar that only holds a note's release.
  Alternative (shorten the note) rejected: changes a note's duration, a fidelity loss.
- R4 Lane names: a LANE option is additive (older readers refused LANE lines before CHART 3 anyway). Decision: last
  option `name="TEXT"` so the text may hold spaces; quotes forbidden inside.
