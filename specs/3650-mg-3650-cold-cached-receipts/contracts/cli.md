# Contract: receipts and the speed command

## Files

- Experiment workspace: `receipts/run-NNNN.json` and `reports/result-NNNN.json`, one pair per finished or stopped run.
  Both are written once and never replaced. `result.json` stays the live view and gains
  `receipt: {file, sha256, cache_state}`.
- Morph: the `--receipts DIR` option (default `HISTORY/receipts` with `--history`) holds `run-NNNN.json`. The stdout
  JSON gains `run_receipt` (the full receipt).

## `python -I receipts.py speed --arm NAME R1 R2 R3 ... --arm NAME R4 R5 R6 ...`

- **Success**: exit 0, the JSON result on stdout and its summary line on stderr.
- **Refusal**: exit 2, with `{"error":"speed.<code>: <detail>"}` on stderr.
