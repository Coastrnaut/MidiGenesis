# Research: MG-3729

- R1 Markers: the chart export writes each SECTION's name as FF06 at its start (chart_expand.cpp), so markers on bar
  lines round-trip without a format change. Decision: markers drive section starts; no MARKER line is added.
- R2 Section starts must be free bar lines because a TAKE note may not cross its section end (expander rule). Decision:
  move or merge, never cut a note. Alternative (split notes) rejected: loses notes.
- R3 Trailing bar: the export's end of track is the song end + 4 quarters (1920 ticks at PPQ 480, else 4*PPQ), and MAP
  events may lie up to 4*PPQ after the song end already (MG-3714). Decision: allow last-section TAKE notes in MAP charts
  to end inside that tail; the importer then needs no bar that only holds a note's release.
  Alternative (shorten the note) rejected: changes a note's duration, a fidelity loss.
- R4 Lane names: a LANE option is additive (older readers refused LANE lines before CHART 3 anyway). Decision: last
  option `name="TEXT"` so the text may hold spaces; quotes forbidden inside.
