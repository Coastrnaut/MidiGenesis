# Quickstart: check MG-5268

Everything runs on stand-ins. Nothing connects, no key store is opened, and no paid program is started by hand.

```text
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target mg_core_tests
ctest --preset agent-ninja-release -R "^core\.mg5(240|268)_" --timeout 900
```

| What | Test | Expected |
|---|---|---|
| All four limits, a dearer, a cheaper, an unknown and the asked model, with and without a usable count | `core.mg5268_other_model` | the amounts of [contracts/worst-case.md](contracts/worst-case.md), worked out by hand in the test |
| The next request after a dearer answer | the same test | not sent; `budget.cost` |
| The reason in session and batch | the same test | names the higher price, or the model without a price |
| Nothing else moved | `core.mg5240_endings`, `core.mg5240_limits`, `core.mg5240_estimate`, `test_provider_budget_sqlite`, `test_real_validation_budget` | green; only the word "charged" became "counted" in two checks |

In every wider run the pattern in `C:/GIT/MidiGenesis-tmp/NOT-OUTSIDE-THE-GATE.txt` is passed to `ctest -E`.
