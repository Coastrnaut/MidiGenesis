# Contract: midigenesis factory parity

```
midigenesis factory parity --catalogue DIR --status FILE --profile funk|industrial [--overrides FILE]
    [--catalogue ... --status ... --profile ...] [--rules judge-400|judge-strict] [--midi-index FILE]
    --out RUN/parity.json [--json]
```

Exit 0 when every row is agree, override or import; 5 when any differ or missing; 2 usage; 3 io.
Refusals: `factory.usage`, `factory.io`, `factory.parity_status_column` (names the column),
`factory.parity_out_path` (report inside the out repository or a catalogue folder), `factory.holdout_path`.
No model call; no writes outside the run folder. Report: data-model.md.
