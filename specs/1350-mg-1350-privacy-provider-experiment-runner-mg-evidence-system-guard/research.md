# Research: MG-1350 cap-prefix check

## R1 Which record says what was sent

- Decision: the fullsong checkpoint only.
- Rationale: `ReplayProvider::send` (tests/tools/real_validation.cpp:1599..1695) writes, per request, a `dispatch` line
  `{event, key, request_hash, utc}` before the inner send, then `answer` `{event, key, request_hash, response}` or
  `failed` `{event, key, provider, code, http_status, before_sending, utc}`. The wire guard that applies the caps is the
  inner provider, so a request the cap refused has a dispatch line followed by `failed` with `before_sending: true` and
  the cap's code. The first line is the `settings` line (real_validation.cpp:5244..5245).
- Alternatives: the wire log (`event: dispatch|result`, real_validation.cpp:1210, 1255): it holds no request digest, so
  it cannot show a changed prompt. Rejected.

## R2 What "equal request" means

- Decision: equal window key (`<window>#<ordinal>`, real_validation.cpp:1606) and equal recorded `request_hash`.
- Rationale: ai::requestHash covers max_tokens, model, schema_hash, system and turns (include/midigenesis/ai/audit.h:79),
  so a cap that shortened the output limit, added a budget note or changed the schema shows up. Recomputing from content
  is impossible: checkpoints keep no request text.

## R3 Cap codes

- Decision: a `failed` line with `before_sending: true` whose code starts with `budget.` or `keyring.`, or equals
  `real.prompt_over_price_limit` or `gen.cap_exceeded`.
- Rationale: these are the refusal codes the wire guard and the GEN gate use for limits (header comment of
  real_validation.cpp lines 21..27, 1060, 4600; the MG-1079 `budget.*` family; key-ring `keyring.*`). A record-write
  failure (`real.record_write`), a pause (`real.paused`), an uncertain request (`real.uncertain`) or a provider error is
  not a cap.
- Alternatives: any failed-before-sending line. Rejected: a pause or a guard refusal would be mistaken for a cap.

## R4 Cell identity

- Decision: the two settings lines must be equal after removing `event`, `song_cap_usd` and `budget_profile_sha256`.
- Rationale: fullsongSettings (real_validation.cpp:5138..5180) lists provider, model, variant, windows, mock, brief id
  and digest, seed and the rest in a fixed order; only those two fields describe the cap. `mock` stays in the compared
  fields, so a mock run is never paired with a real one, and the report's mock label is read from it.

## R5 Paused or resumed runs

- Decision: refuse a checkpoint with a `paused` line, more than one `settings` line or a key dispatched twice.
- Rationale: a resumed run replays saved answers without new dispatch lines and never resends uncertain ones
  (real_validation.cpp:1530..1545, 1620..1640), so its dispatch order is no longer one run's order. A conservative
  refusal keeps the proof simple; resumed pairs can be compared later under a new id if research asks.

## R6 Reading lines safely

- Decision: split on LF, require a final line break, parse each line as a JSON object; any other line is
  `evidence.cap_prefix.damaged` with file name (not path) and line number. No regular expressions.
- Rationale: matches attempt_ledger.cpp's damaged-ledger rule; a cut-off last line can be a dispatch of a request that
  was sent, so it must not be silently dropped.
