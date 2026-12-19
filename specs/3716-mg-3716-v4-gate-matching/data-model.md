# Data Model: MG-3716

No new entities or fields. Behaviour of existing ones:

- **Gate row `onset_shift`** (`chart.gate.onset_shift`): detail is a list of `{lane, bar, pitch, from, to}`; a row is
  emitted only for an unpaired parent note and an unpaired child note of the same pitch within one bar, further apart
  than the onset tolerance.
- **Gate row `note_count`** (`chart.gate.note_count`): detail is a list of `{lane, section, v1, v4}`; `section` numbers
  the parent's sections from 1; a lane-section fails when |v4 - v1| > note_count_share * v1 + note_count_slack.
- **Section span** (internal): [parent tick of the section's first bar - half tolerance, parent tick of its end - half
  tolerance).
