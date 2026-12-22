# Quickstart: MG-2583

Through the tokens (see the group brief), from the slot root:

```text
... cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests mg_studio_tests
... ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.r8_310\.ac01|core\.ai_activity|test_ai_activity_(view|reach))$"
```

Expected: all four pass. See [contracts/ai-activity-additions.md](contracts/ai-activity-additions.md).
