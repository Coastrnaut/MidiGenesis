# Quickstart: MG-1356

```text
ctest --preset agent-ninja-release -R "backlog\.cap_0070\.|^test_provider_latency$|^test_cloud_regression$|^test_provider_factory$"
```

Expected: pass. The check builds Claude and compatible chains to a fake server on 127.0.0.1 with a 400 ms key lookup and
asserts that the audit latency and the chain's elapsed time are under 400 ms, that a failed request after the lookup is
timed the same way, and that a request refused before the lookup reports 0.

Planted failure: removing the subtraction in the audit wrapper (timer started before the key read) fails the check.
