# Data model

| Item | Fields | Rule |
|---|---|---|
| Fill request | track, strategy, seed, `fill_before` | exactly one of `fill_before`, `section`, `from_bar` with `to_bar` |
| Fill bar | 1-based bar | first bar of the section minus one; none for the first section |
| Candidate | id, revision, base revision, counts of changed notes, provenance | the opened project keeps its revision |
