# Contract: `mg_real_run real_validation f0b4-path` (no-send child)

```text
mg_real_run real_validation f0b4-path --mock yes --arm gen|pplus --path-id ID --script FILE
                                      --song-cap-micro-usd N --price-table FILE
```

- A separate subcommand, never a mode of `fullsong` (same rule as MG-1145 `gen-census`).
- Without `--mock yes`: refused before anything runs (exit 7, `f0b4.mock_required`). It accepts no key, authorization,
  ledger, spend or provider option; any of them is a usage error (exit 2).
- Resets the transport spy (MG-1078) at start; builds only the arm's scripted mock adapter (MG-1147 GEN mock for `gen`,
  MG-1144 P+ mock with the shared validator for `pplus`).
- Before each request it applies the MG-1127 per-song cap check: booked worst case so far plus this request's worst
  case (MG-1127 bound over the serialized request, priced with the dated table) compared with N; if it would exceed N
  the path ends `ceiling` and the request is not passed to the mock. A first request over N is a `ceiling` end.
- Other ends (`other`) carry the code that ended the path (a G2/G4 refusal code, `answer_invalid`, script exhausted
  before a final answer: `script_exhausted`).
- Prints exactly one line of canonical JSON (`mg.f0b4.path-result/1`, fields in [data-model.md](../data-model.md))
  and exits 0 for any of the three ends; nonzero only for usage (2), io (3) or refusal (7).
- Writes no file.
