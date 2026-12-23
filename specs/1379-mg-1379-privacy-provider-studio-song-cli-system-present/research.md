# Research: MG-1379

## R1 Which refusals

- **Decision**: the consent and budget refusals of the song flow's plan request (dispatch outcomes `consent_required`,
  `budget_refused`), with or without `--dry-run`.
- **Rationale**: they are the only song-flow refusals that list prerequisites with prose-only items
  (studio_song.cpp:584-585); every earlier refusal (`studio.usage.*`, unknown provider) already ends with an
  envelope code and no list; a refused plan already has `refused_plan.located.code`.
- **Alternatives**: every studio dry run (out of the song CLI artifact; proposed split).

## R2 Source of the code

- **Decision**: `failure.code`, the code `dispatchProvider` returned (studio_provider.cpp:401-435), which is also the
  envelope's `error.code`.
- **Rationale**: one source keeps item, fallback block and envelope equal; the distinct causes already have distinct codes
  (`studio.budget.no_session` vs `studio.budget.exhausted`); store and ledger failures pass their own code through.
- **Alternatives**: a new song-flow code table (duplicates, can drift; rejected).

## R3 Field name and presence

- **Decision**: `reason_code` (string) on the refused item only; `fallback.reason_code` (string) in the refusal error
  result only.
- **Rationale**: mirrors the existing `reason`/`detail` prose fields; absent elsewhere so successful outputs and the MG-2870
  test stay byte-identical.
- **Alternatives**: `code` (collides in meaning with `error.code` of the envelope); null on other items (changes every
  dry-run output).

## R4 Planting the budget-exhausted case

- **Decision**: `studio budget set --session studio --max-output-tokens 1` with consent recorded: admission computes
  `0 + maxTokens > 1` and refuses with `studio.budget.exhausted` (studio_provider.cpp:232-236, 412).
- **Rationale**: offline, deterministic, no prior request needed.

## R5 Test placement

- **Decision**: a new program under tests/cli/studio/song/ registered in tests/cli/CMakeLists.txt (the area has its own
  CMakeLists and Qt CLI harness, `mg_qt_tests` + `mg_ws_cli`), test name `backlog.cap_0093.ac01_emit_reason_code_dry_run_refusal`.
- **Rationale**: the brief's rule (area CMakeLists first); the MG-2870 program stays untouched.
