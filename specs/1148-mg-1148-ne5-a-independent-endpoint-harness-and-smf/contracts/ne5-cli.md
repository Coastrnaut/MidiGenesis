# Contract: `mg_oracle_ne5` command line

```text
mg_oracle_ne5 --identity
mg_oracle_ne5 --song <song.json> --out <dir>
```

- `--identity`: prints three lines `binary_sha256=<hex>`, `sources_sha256=<hex>`, `endpoint_hash=<hex>`; exit 0, or
  exit 2 when the binary or `mg_oracle_ne5.sources` beside it cannot be read.
- `--song ... --out ...`: reads the song input (contracts/ne5-reports.md) and the SMF it names; writes
  `<out>/<song_id>.multiset.tsv` (not on `smf_refused`) and `<out>/<song_id>.ne5.json`.

Exit codes: 0 verdict pass; 1 verdict fail (reports written); 2 refusal with nothing written: unknown or missing
argument, unreadable song file or bad `song_id`, an existing report file (never overwritten), `--out` missing, a path
with a `MidiGenesis-out` or `r6-holdout` component, or an unreadable identity. Every refusal prints one line
`ne5: refused: <reason>` on stderr.

Never: network or provider access, reading any path not named above, writing outside `--out`, time stamps or random
values in outputs.
