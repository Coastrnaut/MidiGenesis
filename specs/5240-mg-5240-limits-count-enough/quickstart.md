# Quickstart: check MG-5240

Only stand-ins answer. No key is read, no provider is contacted, and the paid test client isn't run.

Build `mg_core_tests`, `mg_qt_tests` and `mg_studio_tests`, then run offscreen with a time limit:

```text
ctest --preset agent-ninja-release --timeout 900 -R "^(core\.mg5240_.*|core\.r6_multikey_.*|core\.api_verb_route|test_local_compatible|test_claude_messages|test_stream|test_api_thinking_roundtrip|test_resilience|test_claude_batch_route|test_budget|test_mg5240_failed_request_counts)$"
```

Expected: all pass. Then the areas `tests/ai`, `tests/core_standalone`, `tests/qt` and the command-line suites.

## The code before the feature

The tests of each of the four parts (O2, O3, O4, the clock), run on the code before its change, must build and fail in the cases named in [tasks.md](tasks.md): 5xx in the window limit; a broken-off answer and "too long" in the verb limit; 409, 422, 499, an unknown 4xx and a plain 400 from a compatible address in the window, the verb and the key limit; 5xx refusals in the key limit; each broken usage; one good count above its part;
a batch that isn't taken with 409, 422, 499, an unknown status or a compatible 400; a new cost record after the clock was set back; an input count of 0 in Claude's format; a usage in the body of an error; the counts of a refused whole answer; a broken reasoning breakdown; and the length of returned thinking.

It must pass in the counter-checks, before the change as after it: the statuses of the closed list in every limit ("too long" in the verb limit excepted; a cancelled or expired request of a batch), the two exceptions, reported usage, a failed request of a batch at Claude's own address, a local server without a price (all parts of FR-006), the estimate without
thinking, and the privacy part of `test_api_thinking_roundtrip`. The last one is proven only by the planted faults (k), (l) and (m).

## Faults to plant

Each of the faults in tasks.md must turn at least one test red. They are written down and run only after the owner has been asked.

## By hand (offline)

`test_mg5240_failed_request_counts` does what a person would do in Compose: a cost limit with room for one request, a stand-in service that answers 529, and a second request. The window must show the sentence of the window's own limit, and the stand-in must have seen one request.
