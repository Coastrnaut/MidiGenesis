# Data Model: MG-4538

A practice run (`--mock yes`) marks what it leaves; without the mark it counts as real:

- checkpoint of aisong and bench: first line `{"event":"practice_run"}`; a row of bench's cells.jsonl: `"mock": true`
- `production.json`: `"mock": true`
- `run-mark.json` in the work folder: `mock` and the full path of the `checkpoint`; always written by aisong, by fullsong only in a practice run

Checkpoints, rows and `production.json` of real runs keep their form. In every result, `approval` names the record's id or says that there was none.

The approval record keeps the form of MG-1078. The accepted verdict in the result of `production` gets one more
field, `local_model`: the local model on this computer that the paid record covers.
