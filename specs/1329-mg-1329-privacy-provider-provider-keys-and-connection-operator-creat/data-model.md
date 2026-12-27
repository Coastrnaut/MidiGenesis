# Data Model: MG-1329

## ProviderSettings.keyRingLabel (stored)
- Text, empty by default; a valid key-ring label (1..32 of A-Z a-z 0-9 . _ -, `validateKeyLabel`). Missing in old
  settings = empty = old route (key file / Credential Manager precedence unchanged).

## ConnectKeyPlan (Qt-free, not stored)
- `oldRoute`: true only for an empty label; `source`: KeyRing when the ring holds a key under the label; `refusal`: ok,
  `connect.ring_key_missing` or `connect.ring_label_invalid`. Never holds key text.

## Served-model refusal (audit record, existing fields)
- `failure_code` = `connect.served_model_mismatch` or `connect.served_model_not_reported`, `failure_kind` = policy_refused, `pin_held` = false, `model` = the
  served id (or the requested id when the reply named none, with `model_reported` false), `pinned_model` = the pin.
- Later refused sends: same code, no provider call (no request id, no usage).
- State: Connected -> (mismatch) -> Stopped -> (new connect or pin change) -> Connected.

## Served-model note (FR-012, only when the served model is not the model asked for)
- Batch record (`mg.ai.batch/2`), per request: `served_model`, text of at most 128 bytes; "" = the answer named no model.
  Absent for an answer from the model asked for, a failed or missing result, and in older records.
- Claude Code call record (`mg.studio_cli_call/1`): `model_served` ("" = not reported) and `model_pinned`; both or none.
- Candidate details: `model_served` ("not reported" when empty) and `model_pinned`; both or none.

## Sweep listing row
- `path`, `sha256` (raw blob; null for a skipped file), `size` (null when unreadable).

## Sweep result (JSON `mg.evidence.secret_sweep/1`)
- `repo`, `rev` (full id), `files` (the rows above), `listed`, `scanned`, `skipped`, `skips` [{path, reason: size_limit|unreadable}],
  `findings` [{path, offset, kind: key|key_file}], `result`: clean | found | incomplete. listed = scanned + skipped.
