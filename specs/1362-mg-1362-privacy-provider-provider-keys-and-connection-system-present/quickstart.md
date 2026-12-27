# Quickstart: MG-1362

Build the agent Release preset, then from the build folder run (through the test token):

```text
ctest --preset agent-ninja-release -R "^(backlog\.cap_0076\.ac0[12]_.*|backlog\.r8_304\.ac0[12]|test_provider_parameters_panel|test_ai_connection_e2e|core\.claude_connect|governance\.interface_index)$" -j 8
```

Expected: every test passes; the new tests print `provider_limits_check: OK` or `PASS` for the slots. No test opens a
network connection beyond the scripted models port.
