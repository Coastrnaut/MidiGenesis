# Contract: `mg_evidence stream` and the stream checks (MG-1334)

Exit codes follow mg_evidence: 0 pass, 2 usage, 3 unreadable input, 7 refused with nothing written.

## `mg_evidence stream create --streams DIR --lane L --key-label LABEL --cap-usd C --approval TEXT [--clock T] [--json]`
- The option is `--key-label`, not `--key`: mg_evidence refuses the value of any option whose name ends in `key` as
  secret-like before dispatch (secret.h), so a label passed as `--key` could never reach the command.
- `stream` is one raw command (cli.h `raw`): `hold` hands the words after `--` to its child unparsed; the command runs
  the secret-like rule itself over every word.
- Writes `DIR/L/{stream.json,cap.json,ledger.jsonl}` (data-model.md) atomically (temporary sibling, then rename).
- Refusals (exit 7, code `stream.<code>`): `exists`, `lane_invalid`, `key_secret_like`, `approval_secret_like`,
  `cap_invalid`, `approval_missing`, `key_fenced` (names the lane that fences it), `sealed_boundary`.
- Prints `stream create: <L> key <LABEL> cap <C> USD, ledger <path>, lock <name>`; `--json` prints the stream record.

## `mg_evidence stream show --streams DIR [--json]`
- Read-only. Per stream: `lane`, `key`, `cap_usd`, `ledger`, `run_lock`, `lock` (`free` | `busy`), `used_micros`,
  `remaining_micros`; a damaged stream is listed with `error` and never repaired.

## `mg_evidence stream lock-check --streams DIR [--lane L]... [--json]`
- Read-only; holds locks only while it runs. Report `{"locks": [{"lane","name","state"}], "distinct_names": bool,
  "exclusive": bool, "independent": bool}`; exit 0 when all three are true, 7 otherwise.

## `mg_evidence stream hold --streams DIR --lane L -- <command...>`
- Takes the lane's run lock (refusals `stream_busy`, `stream_lock_unavailable`), runs the command as a child while
  holding it, releases it and returns the child's exit code. The operator's way to hold a stream across steps and the
  tests' deterministic second holder; it sends nothing itself.

## Preflight (`mg_evidence run-preflight`, `run`, `run-all`) for a paid profile with `stream`
- Step `stream` between the `spend` key checks and the journal replay; refusals listed in data-model.md; passing detail
  `stream <L> key <LABEL> cap <C> USD (own ledger, own lock)`.
- Without `stream`: unchanged result plus the note `stream_unregistered: <lane> runs without a spend stream`.

## Run lock (`run`, `run-all`)
- Taken before anything is written; held to the end. `run-all` passes `--stream-held yes` to its entries.
- Refusals: `evidence.refused.stream_busy`, `evidence.refused.stream_lock_unavailable`,
  `evidence.refused.stream_lock_not_held`.

## Never
No provider contact, no key or credential read, no spend authorized; no key material, prompt, response or e-mail in
any stream file or report.
