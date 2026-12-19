# Contract: occurrences join --by-position

`midigenesis occurrences join --by-position --before SIDECAR.json --after SIDECAR.json --before-midi A.mid --after-midi B.mid [--out FILE.json]`

- Exit 0: join written (stdout or `--out`); byte-identical on repeat.
- Exit 2: a missing option, an extra option, or `--trace` with `--by-position`.
- Exit 3: unreadable input, or `--out` exists.
- Exit 5: `occurrences.schema`, `occurrences.midi`, `occurrences.midi_mismatch`, `occurrences.lineage_missing`.
- `occurrences lock-check --lock L --join J` reads the result exactly like a trace join.
