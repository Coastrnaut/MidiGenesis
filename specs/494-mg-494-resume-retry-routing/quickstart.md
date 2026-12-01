# Quickstart: MG-494 validation

Offline only; every provider is a labelled mock.

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "resume_routing|provider_factory|tool_loop|retry_policy|request_journal|provider_budget" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "resume_routing|tool_loop|retry_policy" -j 16
```

Expected:

- `core.resume_routing_standalone`: crash-point matrix of a three-turn loop - for every interruption point the
  resumed run's provider calls equal the calls not yet answered (plus exactly one when a person retries an unknown
  turn); final transcript equal to the uninterrupted run; lost propose tool answered with is_error, not re-run;
  linked intents charge once (journal = ledger = accounted); retry chains with a ledger binding create one ledger row
  per attempt; renewal and switch refusals for agents, same profile, missing consent and unresolved turns.
- `test_resume_routing_sqlite`: the same loop interrupted on a SQLite file, reopened, resumed: zero repeated calls.
- `test_provider_factory`: durable retry owner -> one adapter call on 503; `factory.retry_owner` for nested retries;
  adopted reservation -> one ledger row, linked journal entry, equal totals.
