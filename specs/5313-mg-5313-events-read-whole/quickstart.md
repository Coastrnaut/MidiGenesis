# Quickstart: MG-5313

Made-up songs in temporary folders and a stand-in provider. Nothing reaches a provider.

## Build and test (in the tree that the lead names)

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target mg_studio_tests mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "mg_5313|mg_5309|mg_4749|mg_4765|mg_4783|mg_4871|run_policy|batch_campaign|damage_context|workspace_durability" --output-on-failure
```

Expected: every `backlog.mg_5313.*` test passes and its neighbours stay green.

## What to look at

1. `resume_sends_nothing`: the stand-in counts 0, the window names the reason, and with the page put back Resume asks about the open request first.
2. `song_stays_usable`: the same damaged song opens and can be undone, edited, saved and exported.
3. `a_stop_is_never_refused` and `offline_run_goes_on`: with the same broken list the stop is stored, and an offline plan starts and ends.
4. The guide's paragraph and the limit about older copies ([spec](spec.md), "Known limits").

The rule itself is in the [contract](contracts/records-whole.md), the list of deciding places in [research.md](research.md), section 5.
