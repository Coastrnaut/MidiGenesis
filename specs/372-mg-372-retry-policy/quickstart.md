# Quickstart: MG-372 Retry policy

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "retry_policy" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "retry_policy" -j 16
```

Expected: `core.retry_policy_standalone` prints `retry_policy_check: OK`; `test_retry_policy_sqlite` passes.

Scenarios (mock providers only; no real request):

1. 503, 503, success -> 3 requests, chain of 3 linked attempts, response returned for attempt 3.
2. 500 forever -> 3 requests, last step `exhausted`, task failed, explicit retry by the person creates attempt 4;
   agent/system refused; attempt 7 refused by the hard maximum.
3. Timeout after send -> 1 request, attempt uncertain, one pending decision; billable explicit retry without
   acknowledgement refused, with acknowledgement attempt 2.
4. 429 (retry-after 1 s), 529, spend limit -> 1 request each, action `pause`, task interrupted; `retryAfterPause`
   links the MG-493 ledger attempt.
5. Persisted accounting -> close and reopen: identical attempts, links, numbers, decisions and journal budget totals;
   no request sent on reopen.
