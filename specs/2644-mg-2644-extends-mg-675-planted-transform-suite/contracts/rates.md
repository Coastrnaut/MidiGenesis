# Contract

`planted_rates.h` (namespace `mg::analysis`):

- `MotifDetector`: a function from a song and a passage to findings. `topVoiceDetector()` and `allVoicesDetector()` wrap the
  two product detectors.
- `plantedRates(songs, detectors)`: the report of [data-model.md](../data-model.md). Each song brings its notes and its set
  of labels.
- `labelEventProblems(before, after, label)`: one line per event that is missing in the label, extra, wrong or named twice.
  Accepts planted-copy labels and seeded-fault labels.
- `findingHolds(song, passage, finding)`: true when the notes carry the reported relation.

`reorderSections` (MG-707) now also moves tempo and metre statements; its errors stay as they were.

The report `tests/r6/transforms/detector-rates.json` is written by
`mg_core_tests planted_rates_check rates tests/fixtures tests/r6/transforms --write`.
