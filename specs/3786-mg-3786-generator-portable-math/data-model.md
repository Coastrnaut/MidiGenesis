# Data model

## `note_table_v1.tsv`

Comment lines start with `#` (schema `mg.note_table/1`, reason, commit). Rows, sorted: `kind<TAB>id<TAB>seed<TAB>notes<TAB>sha256`

- `kind`: `strategy`, `editor`, `refine` or `song`
- `notes`: number of notes; a strategy that refuses its input has `-1` and the error code in place of the checksum
- `sha256`: of the canonical note list; for `song` of the MIDI file

A row is unique by kind, id and seed. A changed value is written to `note_table_v2.tsv` with its reason.
