# Quickstart: MG-1306

Build the agent Release preset, then (through the test token):

```text
ctest --preset agent-ninja-release -R "^(backlog\.cap_0020\.ac0[12]_.*|backlog\.r8_207\..*|core\.bar_diff_request|core\.provider_routing|backlog\.mg_3551\.ac01_names_are_plain_for_ai|test_context_chain|governance\.interface_index)$" -j 8
```

Expected: all pass; the existing MG-2480 and MG-488 checks stay byte-identical.
