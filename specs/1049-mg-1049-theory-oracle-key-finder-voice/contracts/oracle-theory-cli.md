# Contract: mg_oracle_theory command line

```
mg_oracle_theory check NOTES.json [--profile kk|temperley] [--definitions 1|2] [--performed]
mg_oracle_theory compare RESULT.json EXPECTED.json      # contract use: field-subset comparison
mg_oracle_theory check ... --plant interval|rotation|voice-order|cadence-order   # test-only
```

- `check`: prints one `mg.theory.reference_result/1` object, Python `json.dumps(sort_keys=True,
  separators=(",", ":"))` layout plus newline; exit 0.
- Exit codes and messages as the Python reference: 2 usage (`usage error: ...`; `--performed` without
  `--definitions 2`; `--profile as` retired (message: "profile as is retired from the oracle scope; no primary claim uses it; port with the G21d values if one ever does"); unknown option), 3 io (`io error: ...`), 5 validation
  (`validation error: <field>: <reason>`, including "not JSON"), 1 internal (`internal error: ...`).
- `compare`: prints `ok` or one `MISMATCH <path> expected <x> got <y>` line per difference, last line
  `oracle theory compare: <n> fields, <m> mismatches`; exit 0 when m = 0, else 1. Absent-rule assertions fail when a
  finding of that rule exists.
- `--plant` is not part of the consumer contract; E51/E52 call sites (MG-1050) never pass it.
