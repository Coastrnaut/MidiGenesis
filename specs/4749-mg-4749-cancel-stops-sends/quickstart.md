# Quickstart: MG-4749

Build `mg_core_tests`, `mg_studio_tests` and `MidiGenesis` in the Ninja Release preset, then run with a test token:

```text
ctest --preset agent-ninja-release -R "^(core\.run_send_gate|backlog\.mg4749\.)"
```

Expected: every test passes. No real model, no network.

By hand with a stand-in or local model: Create > Run controls, start a song in Compose with AI, press Pause, wait for "Paused", press Resume,
press Cancel run. The Session tab lists what was answered and doesn't offer Resume interrupted run.

Plants, each of which must turn a window test red: see T021, T032, T040 and T047 in [tasks.md](tasks.md).
