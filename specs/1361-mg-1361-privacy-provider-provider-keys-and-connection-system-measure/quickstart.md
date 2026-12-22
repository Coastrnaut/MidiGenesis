# Quickstart: MG-1361

```
ctest --preset agent-ninja-release -R "^(backlog\.cap_0075\.ac0[1-3]_.*|governance\.offline_probe_(selftest|negative)|core\.model_parameters|core\.claude_connect|test_ai_connection_e2e|governance\.interface_index)$"
```

Expected: the 20 ms helper caught 20/20; Claude's fitted timeout above 120 s at 32,000 tokens and the chain configured
with it; the capability check sends 0 requests before approval and exactly 1 after; nothing reaches a real model.
