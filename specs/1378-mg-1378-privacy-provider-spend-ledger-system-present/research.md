# Research: MG-1378

## R1 Which run is "two songs with varied attempts"

- **Decision**: the song factory run folder (`cells/<n>/<attempt>/record.json`, `mg.factory.attempt/1`).
- **Rationale**: it is the one product record with songs (cells) and several attempts per song, each with its own usage
  block (factory_run.cpp:773) and state (replied, refused, failed, uncertain).
- **Alternatives**: the mg_real_run fullsong records (one song per run folder, windows not attempts); the workspace
  provider ledger (attempts per budget session, no song).

## R2 Missing usage

- **Decision**: `usage.reported == false` (or no usage block, or an unreadable record) makes every token field of that
  attempt `missing`, whatever numbers follow.
- **Rationale**: the writer stores `inputTokens`/`outputTokens` of a `TokenUsage` whose `reported` is false as 0
  (provider.h:119 says such a value is never "zero tokens").
- **Alternatives**: changing the writer to null counts (changes existing record bytes and every reader; rejected).

## R3 Reasoning tokens

- **Decision**: add `usage.reasoning_tokens` only when `TokenUsage::reasoningReported` (provider.h:127-129) is true; the
  report tags reasoning `reported` only from this field and only when `usage.reported` is true.
- **Rationale**: `reasoningTokens` is already part of `outputTokens` and only meaningful with a breakdown; deriving a
  "hidden" figure is exactly the planted defect of the acceptance.
- **Alternatives**: always writing `reasoning_tokens: 0` (reads as reported zero; rejected).

## R4 Which dry run has "multiple roles"

- **Decision**: `mg_real_run aisong --dry-run yes` (real_validation.cpp:7188): one plan stage and the coordinator's role
  calls (`--max-calls`, at most 32).
- **Rationale**: the only dry run that covers a plan request and several roles' requests; it already refuses any send
  (`real.dry_run_send`, real_validation.cpp:2223).
- **Alternatives**: `studio provider send --dry-run` (one request, no roles); `factory plan` (one call per cell).

## R5 Integer bounds

- **Decision**: one helper `dryRequestBounds(firstInput, requests, maxTokens, price)` returning, per request number j,
  `input = firstInput + j*(maxTokens + kDryTurnReturnTokens)`, `output = maxTokens`, and
  `reservation_micros = ceil((input*inRate + input*cacheWriteRate + output*outRate) / 1e6-per-token unit)` in integers
  (rates as whole micro-USD per million tokens), plus stage totals; the decimal `worst_usd` stays as computed by
  `dryCellUsd` and the test checks it is not below the integer reservation.
- **Rationale**: SC-002 needs whole numbers the test can recompute; today's decimal path is kept for byte stability of
  existing fields.
- **Alternatives**: replacing `worst_usd` (changes existing dry-run fields; rejected).

## R6 Mock usage source

- **Decision**: the run's wire log (`<run>/wire.jsonl`), whose result events carry `role` and usage (the same lines
  `wireLogTotals` reads, real_validation.cpp:1351), plus `<run>/result.json` for identity (`schema mg.real.aisong/1`,
  provider, model, seed, `max_tokens`, `plan_max_tokens`, `role_loops`) and the mock flag (`mock_adapter_calls`).
- **Rationale**: per-request usage with role labels already exists there; the comparison adds no new writer to the run.
- **Alternatives**: `per_role_calls` in result.json (counts only, no usage).

## R7 No charge implied

- **Decision**: the comparison copies only reported token counts; the wire log's `charged` field is never read into the
  output; money columns are `reservation_micros` (dry) and `mock_micros: 0` with `money_source: "mock"`.
- **Rationale**: FR-010; a mock run cannot spend and a dry run sends nothing.
