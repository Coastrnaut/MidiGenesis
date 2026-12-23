# Quickstart: MG-1364

```
ctest --preset agent-ninja-release -R "^backlog\.cap_0078\.|^core\.api_verb_route$|^core\.failover_policy_standalone$" -j 8
```

Expected: six cap_0078 tests pass; each planted fault (tasks.md) fails its own test when enabled.
