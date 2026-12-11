# Contract: `mg_evidence reproduce label`

```text
mg_evidence reproduce label --leg LEG.json [--track TRACK.json] --protocol PROTOCOL.tsv --out RECORD.json
                            [--claim-origin LABEL] [--root DIR]
```

- `--track` is required when the leg ran; ignored (and not read) when it did not.
- Writes RECORD.json (`mg.reproduce_leg/1`, schema `docs/cli/schema/evidence-reproduce-leg.schema.json`); refuses to
  overwrite an existing file and refuses an `--out` under `out/r6-holdout`, the frozen bin-root or a run of record.
- stdout: one line `reproduce label: <leg_id> origin=<origin> outcome=<outcome> conflict=<yes|no>`.

| Exit | Meaning |
|---|---|
| 0 | record written |
| 7 | refused (MG-1023 exit table; lead decision, the earlier draft said 1): unknown entry verdict (names the entry), missing source tree hash, unknown commit, Windows leg off the record host, claim not given by the rules (names the patch or reason), output exists |
| 2 | usage error |
| 3 | the record cannot be written |
