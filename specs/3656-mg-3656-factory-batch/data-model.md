# Data model: MG-3656

- **Arm** `mg.factory.arm/1`: `route` cli|api|mock; `sheet` (`create-v1`); `model`; `effort` ("" or low..max);
  `max_tokens` (1..128000, default 8192); `pause_limit` (1..95, default 95); `cli_version` (cli); `mock` (path of a
  `mg.factory.mock/1` file, mock only). Label = sha256 of the canonical arm without `mock` path text but with the mock
  file's sha256.
- **Pool** `mg.factory.cells/1` (an MG-3653 `mg.factory.pool/1` brief pool is converted to it; `run.json` pins
  `pool_schema` and `pool_sha256`): `cells` [{`number` 1..9999 unique, `title` unique non-empty, `brief` 1..4000 chars,
  `seed` integer}].
- **Mock** `mg.factory.mock/1`: `default` reply and `cells` {"<number>": reply}; reply = {`text`} | {`turns`: [..]} |
  {`failure`: {`kind`, `code`, `message`}} | {`delay_ms`}.
- **Run pin** `run.json` `mg.factory.run/1`: label, arm, pool_sha256, settings, cells [{number, title, request_sha256}].
- **Attempt record** `cells/NNN/attempt-K/record.json` `mg.factory.attempt/1` (renamed from `mg.factory.cell/1`,
  eng-r8-assessment §3; frozen at the drop-1 merge): song_id (label:cell), purpose (study|pilot|smoke|dev|conformance,
  pinned in run.json, default dev), route_assigned, route_actual, route_match, consent_receipt_id (sha256 of consent.json
  or none), budget {receipt_id (usage reading sha256 or none), usage_before, usage_source entered|reader|none}, actor
  (`tool:midigenesis-factory@VERSION`; the join carries its own actor; release.json names `person:NAME`), run label, cell number/title/seed, attempt,
  state (sending|replied|held|refused|failed), request_sha256, route identity (route, provider, mock, cli version,
  auth mode, flags sha), started_at, ended_at, outcome code/message, usage (in/out tokens, reported), stop reason,
  turns, reply_sha256, joined {sha256, parent_sha256, seams [{kind, at}]}.
- **Cell state** = latest attempt state; `sending` with no end = `uncertain`; no attempt = `pending`.
- **Status** `status.json`: state (planned|running|paused|stopped|done), reason, counts, updated_at.
- **Usage** `usage.json`: five_hour_percent, weekly_percent, read_at (epoch s), source "entered".
- **Consent** `consent.json` (owner decision 201): label, route, model, cli_version, plan_sha256 (sha256 of run.json), cells, accepted_at.
- **Pilot**: `run.json` `pilot` (0 = none); `release.json`: author, released_at. Frozen bytes: `cells/NNN/request.txt`.
- Jobs: 1..16, default 8 (MG-3668).
