# Quickstart: check MG-5240

Only stand-ins answer. No key is read, no provider is contacted, and the paid test client isn't run.

Build `mg_core_tests`, `mg_qt_tests` and `mg_studio_tests`, then run offscreen with a time limit:

```text
ctest --preset agent-ninja-release --timeout 900 -R "^(core\.mg5240_.*|core\.r6_multikey_.*|core\.api_verb_route|test_local_compatible|test_api_thinking_roundtrip|test_budget|test_mg5240_failed_request_counts)$"
```

Expected: all pass. Then the areas `tests/ai`, `tests/core_standalone`, `tests/qt` and the command-line suites.

## The code before the feature

The commit with only the tests must build and fail in the cases named in [tasks.md](tasks.md): 5xx in the window limit, a broken-off answer in the verb limit, 5xx refusals in the key limit, each broken usage, and the length of returned thinking.
It must pass in: 4xx in every limit, reported usage, a batch's failed item, and the estimate without thinking.

## Faults to plant

Each of the faults in tasks.md must turn at least one test red.

## By hand (offline)

`test_mg5240_failed_request_counts` does what a person would do: a cost limit with room for one request, a stand-in service that answers 529, and a second request. The window must say that the limit is reached, and the stand-in must have seen one request.
