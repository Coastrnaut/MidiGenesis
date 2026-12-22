# Contract: early notes in charts (MG-4037)

- A pattern note pushed ahead of its section's first beat by its own negative `late=` belongs to that section's first
  bar and sounds at its pushed time, in the end of the previous section.
- In the song's first section it starts at tick 0, with the note `chart.note.early_start` once per section and lane.
- Any other note outside its section's bars refuses the chart: `a note of lane L (pattern P) in section "S" starts at
  tick T, outside its bars 1..N`.
- A chart that built before this change exports the same bytes and the same standard error.
