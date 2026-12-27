# Quickstart: MG-1371

Build through the build token, then run through the test token:

```text
ctest --preset agent-ninja-release -R "^backlog\.cap_0085\.|^core\.final_turn$" -j 8
```

Expected:
- `backlog.cap_0085.ac01_tell_model_remaining_budget_turn` passes: follow-up requests say 3, 2, 1 calls left and
  2500, 1800, 1400 tokens left; the unknown-usage case; off is byte-identical; the final turn gets nothing new.
- Planted fault (the starting figures every turn) makes it fail.
- `core.final_turn` (MG-1101) unchanged. 0 network, 0 USD.
