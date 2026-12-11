# Contract: `mg_oracle_ne5` command line

```text
mg_oracle_ne5 --identity
mg_oracle_ne5 --song <song.json> --out <dir>
```

- `--identity`: prints three lines `binary_sha256=<hex>`, `sources_sha256=<hex>`, `endpoint_hash=<hex>`; exit 0, or
  exit 3 (io) when the binary or `mg_oracle_ne5.sources` beside it cannot be read.
- `--song ... --out ...`: reads the song input (contracts/ne5-reports.md) and the SMF it names; writes
  `<out>/<song_id>.multiset.tsv` (not on `smf_refused`) and `<out>/<song_id>.ne5.json`.

Exit codes (MG-1023 table): 0 verdict pass; 5 verdict fail (reports written); nothing is written for the others:
2 usage (unknown or missing argument, `--out` missing); 3 io (unreadable song file, binary or manifest, so the identity
cannot be read); 7 refusal (bad `song_id`, an existing report file (never overwritten), a path with a
`MidiGenesis-out` or `r6-holdout` component); 1 internal error only. Each of 2, 3 and 7 prints one line
`ne5: refused: <reason>` on stderr.

Never: network or provider access, reading any path not named above, writing outside `--out`, time stamps or random
values in outputs.
