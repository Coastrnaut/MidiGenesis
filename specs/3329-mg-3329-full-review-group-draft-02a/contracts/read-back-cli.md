# Contract: `midigenesis generate --prompt TEXT --read-back [--json] [--tempo N] [--key NOTE:scale] [--meter N/D] [--bars N] [--seed N]`

- Writes no file; `--out` and `--project` are not needed (and ignored with a notice if given). Exit 0.
- Without `--prompt`: exit 2, `--read-back needs --prompt`.
- Text output, one line per field, then the unresolved words:
  `read-back tempo: 90 BPM (stated "ninety beats a minute")`
  `read-back key: D minor (stated "in D minor")`
  `read-back metre: 4/4 (default of preset progressive_trance)`
  `read-back length: 64 bars (default of preset progressive_trance)`
  `read-back sections: intro, verse, ... (default of preset progressive_trance)`
  `read-back instruments: lead, pad, bass, drums (default of preset progressive_trance)`
  `read-back key: E minor (edited)` / `read-back tempo: 72 BPM (inferred from "slow", low end of preset lofi_hiphop)`
  `read-back unresolved: "lazy", "groove"` or `read-back unresolved: none`
- `--json`: one object, schema `mg.brief_readback/1`, fields as in data-model.md, keys sorted.
