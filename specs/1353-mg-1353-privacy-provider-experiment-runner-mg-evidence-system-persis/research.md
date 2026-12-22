# Research: MG-1353 lane cell outcomes

## R1 Where an attempt's outcome comes from

- Decision: `record` reads the attempt's paid-client folder (`result.json` for `mock`, `wire.jsonl` result lines for
  tokens, served model and failure), the cell file and `--rc` (the driver's observed exit code).
- Rationale: the client writes no exit code to its folder (real_validation.cpp ends with `return code`); the wire log
  is the only per-request record with `response_model` and the failure fields (real_validation.cpp:1256..1290).
- Alternatives: reading the client's stdout (not stored); adding an exit-code file to the client (product change, not
  needed).

## R2 Spend refusal vs rate limit vs local cap

- Decision: spend refusal = a result line with `ok` false, `failed_before_sending` false, `http_status` in {400, 402,
  403} and a `failure_message` containing one of "credit balance", "usage limit", "spend limit", "spending limit",
  "usage_limit" (the phrase list of src/ai/factory/factory_run.cpp:80, without "login"); `http_status` 429 = rate
  limit; `failure_code` starting `budget.` or `keyring.` = local cap (`failed`, note `local_cap`).
- Rationale: the owner's rule names provider refusals ("reached your specified API usage limits", "Your credit balance
  is too low"); ledger caps are not account balances (CLAUDE.md "Paid key switching").
- Alternatives: any HTTP 400 (would turn invalid requests into key switches, rejected).

## R3 Zero-token streak

- Decision: `record` appends `cell_outcome cell=<id> attempt=<n> rc=<n> tokens=<n> outcome=<class>` to the lane log;
  the streak is the number of trailing `cell_outcome` lines with `rc=3 tokens=0` after the last `streak_clear` line.
  Reaching the limit (default 3, `--streak-limit 1..20`) appends `lane_stop reason=zero_token_streak count=<n>` and
  exits 5; `resume` and `rerun` refuse while the last of `lane_stop`/`streak_clear` is a `lane_stop`, and also count
  the trailing streak themselves (`--streak-limit`, default 3) so a driver that skipped the stop line is still stopped.
- Rationale: the lane log is already the per-lane ordered record (MG-1220 reads `spend_refusal`/`rate_limit` lines);
  cross-cell order lives only there.
- Alternatives: per-cell counts (miss a streak spread over cells).

## R4 Create-only records and the attempt ledger

- Decision: the outcome file is written with `atomicWrite` only when absent (else 7 `attempt_exists`); the matching
  `mg.evidence.attempt/1` event goes through `ledger::checkAppend` before any write (order, duplicate, double halt);
  class → status: ok→ok, failed→failed, spend_refusal→spend_refusal, rate_limit→rate_limit, uncertain→failed (note
  `uncertain`). Write order: ledger check, outcome file, ledger line, lane-log line; a write failure after the first is
  exit 3 and the next `record` of the same attempt refuses (the operator inspects; no silent repair).
- Rationale: reuses the existing append-only rules; no new status in the ledger's fixed set.

## R5 Key fence

- Decision: `lane-keys.json` (operator-written) lists each lane's keys in order and its ledger label; `fence` appends
  one `mg.evidence.key_fence/1` line to `key-fences.jsonl` and one `key_fence` line to the lane log; `fence-check` reads
  key-ring ledgers given as `--ledger LABEL=FILE` (format `mg.keyring_ledger/1`, read only) and refuses a fenced key
  listed with `removed` false in a ledger other than its owner, two lanes naming one ledger label, or one key in two
  lanes. The key ring's ledger is never written.
- Rationale: the key ring's ledger is product state owned by the studio key commands (src/cli/studio/studio_keys.cpp),
  whose remove also touches the credential vault; an evidence tool must not. The check makes a forgotten removal visible
  before the lane starts.
- Alternatives: editing the key-ring JSON directly (bypasses the product's rollover and journal rules; rejected).

## R6 Rerun specification

- Decision: `rerun` writes `cells/<cell>/attempt-<N+1>.json`, a copy of the cell file with `attempt` N+1, `key_label`
  set to the next key, `rerun_of_attempt` N and the attempt-N outcome file's sha256, refusing when that file exists (it
  may be an MG-1220 CLI switch spec for attempt 2).
- Rationale: same layout as MG-1220 (`cells/<safe id>/attempt-2.json`), so a driver reads one place.
