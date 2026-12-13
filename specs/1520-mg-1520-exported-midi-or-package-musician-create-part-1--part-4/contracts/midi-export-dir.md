# Contract: `midigenesis midi-export FILE --dir DIR`

- `DIR` is missing: it and its missing parents are made; exit 0; the output line is unchanged.
- `DIR` or one of its parents is a file: `production.no_parent`, exit 3, nothing written.
- Any refusal of song or options: the code and exit code as before, no folder made.
- A failed write: the staging folder and the empty folders made for it are gone.

The exporter's default (option off) refuses a missing folder with `production.no_parent`, as before.
