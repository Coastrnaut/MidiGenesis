# Contract: `studio metrics --smf-roundtrip` (MG-1871)

`midigenesis_ws studio metrics (--input FILE | --project DIR ...) --smf-roundtrip [--json]`

- Exit 0 with the usual `mg.studio.metrics/1` result plus `smf_roundtrip` (see data-model.md), whatever `changed_count`.
- Exit 2 `studio.usage.smf_roundtrip` when `--seeds` is also given; nothing is computed.
- Without `--smf-roundtrip` the result is unchanged (no `smf_roundtrip` field).
- No file is written and the song is not changed.

Table line format: `<id> | <original> | <re-read> | <changed>` where numbers use 6 significant digits, a null value is
`unknown`, and the last column is `changed` or empty. Header: `metric | original | re-read | changed`.
