# Quickstart: MG-1366

```
ctest --preset agent-ninja-release -R "^backlog\.cap_0080\.|^backlog\.cap_0521\.|^core\.plan_continuation$|^backlog\.cap_0007\.ac01_length_stop_reasoning_breakdown$" -j 8
```

Expected: every row of contracts/reply-classification.md holds; MG-1128 continuation still continues once from the
normalised cut-off reply; the planted 16-note run is flagged.
