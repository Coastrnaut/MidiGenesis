# Quickstart: MG-5309

Every run uses a stand-in for Claude and folders of its own. Nothing reaches a provider.

## Build and test (in the tree that the lead names)

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target mg_studio_tests mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "mg_5309|mg_4650|mg_4802|budget_limits" --output-on-failure
```

Expected: every `backlog.mg_5309.*` test passes, and so do the neighbours of MG-4650 and MG-4802.

## What each group shows

1. A crash: `killed_studio_names_the_request` ends a child studio while the stand-in holds its answer. The next window names the request once, the one after that
   doesn't, and the used limit still refuses.
2. An unusable record: `missing_record_sends_nothing` and its neighbours. The stand-in counts 0; after Start a new count it counts 1.
   A record that is only old, empty or closed for a moment is never replaced: `older_record_goes_on`, `unreadable_for_a_moment_is_kept`.
3. Two studios: `running_studio_is_left_alone`, `last_request_goes_once` and `two_studios_replace_once`.
4. No text: `no_text_in_the_record` reads every byte of the folder.

The planted faults are in the table of [plan.md](plan.md); they are run only after the owner's own yes, each in a separate tree with its own log.
