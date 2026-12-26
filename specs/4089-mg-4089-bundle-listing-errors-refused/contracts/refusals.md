# Contract: refusals of an incomplete listing

| Command | When | Exit | Code | Files |
|---|---|---|---|---|
| `mg_evidence bundle write RUN [--out FILE]` | a folder of RUN, or RUN itself, can't be listed to its end; an entry's kind can't be read | 3 | `evidence.io.list` | none written; an earlier bundle and its manifest unchanged and named in the text |
| `mg_evidence run-all` | the same, at its bundle step | 3 | `evidence.io.list` | the run's files stay; the step is not recorded as done |
| `mg_evidence lineage check BUNDLE [--lineage DIR]` | DIR can't be listed to its end | 3 | `evidence.io.list` | none; no outcome |

Unchanged: `evidence.io.run` for a missing or empty run, `evidence.io.zip64` for more than 65,535 files, `evidence.io.lineage` for a missing lineage folder.
