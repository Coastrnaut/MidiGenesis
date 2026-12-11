# Contract: GEN mock F16 run

```
real_validation fullsong --mock yes --variant tool_use --gen yes --form F16 --out <dir>
                         --mock-script gen_f16 | gen_f16_fail_window --mock-fail-window <K>
```

(`--gen yes` and `--form F16` are the GEN-route and form switches of MG-1145/MG-1133; their landed names are used.)

- Mock adapter only; `--mock yes` is required with any `gen_f16*` script (else exit 2); spy must stay 0.
- Same quiet-window and bin-root guard as gen-replay.
- Writes `result.json` with the `gen_f16` verdict (data-model.md), the MG-1134 log with receipt rows and the snapshot
  store.
- Exit (MG-1023 table): 0 = `complete` (16/16); 5 = `incomplete` (stdout and `failed_windows` name the windows) or
  `gen.input_ceiling` or `gen.receipt_count`; 7 = guard refusal; 2 = usage; 1 = internal error only.
