# Data model: MG-3821

- **CaseTally**: rows of `kind` (text), `required` (count), `run` (count). `problems()` lists every row where they differ as
  "<kind>: ran <run> of <required>"; an empty tally is a problem too.
- **SongResult** (census): report text, failure lines and counters of one song, joined in song order at the end.
