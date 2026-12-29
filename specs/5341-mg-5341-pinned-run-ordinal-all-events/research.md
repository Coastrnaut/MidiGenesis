# Research: MG-5341

## D1 How to count them all

- **Decision**: the same call with the largest 32-bit limit, as `songLabel` does.
- **Alternatives**: a new counting question of the store, which would not load the events. Better for very long histories, but every kind
  of store and every stand-in in the tests would have to get it. Not needed for a history that `songLabel` already loads in full.

## D2 A test without a million events

- **Decision**: a stand-in reader says "two events at the pinned time" only when it is asked for at least 1,000,002 events. This is what a
  store with such a history answers. It passes all other questions to a memory store.
- **Consequence**: the class that passes questions on exists inside `damage_context_check.cpp`. It moves to a header, so that it is not
  written twice.

## D3 Other places with a limit

- **Finding**: `src/workspace/decided_drafts.cpp`, `history_manifest.cpp` and `storage_budget.cpp` also stop at 1,000,000 events, and
  several files in `src/orchestration` at `kMaxCandidateEventsScanned`. None of them makes ids.
- **Decision**: not changed here.
