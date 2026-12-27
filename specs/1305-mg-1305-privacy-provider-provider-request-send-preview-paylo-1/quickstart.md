# Quickstart: MG-1305

Build the agent Release preset, then (through the test token):

```text
ctest --preset agent-ninja-release -R "^(backlog\.cap_0019\.ac0[1-3]_.*|test_payload_inspector|test_payload_inspector_dialog|test_privacy_payload|governance\.interface_index)$" -j 8
```

Expected: all pass. Traffic only to 127.0.0.1 mock servers; keys are planted at run time.
