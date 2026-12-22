# Contract: key_report denominator and tracks (MG-2830)

- Present only with `--key-report` (unchanged opt-in); absent otherwise; `--replay` ignores the option as before.
- Fields and invariants: see data-model.md.
- Existing fields keep their names, values and order; the two new fields follow `tonic_agrees`.
- Determinism: same arguments give byte-identical JSON.
