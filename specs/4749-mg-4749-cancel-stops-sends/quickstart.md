# Quickstart: MG-4749

Build `mg_core_tests`, `mg_studio_tests` and `MidiGenesis` in the Ninja Release preset, then run with a test token:

```text
ctest --preset agent-ninja-release -R "core.run_send_gate|gui.run_controls_stop_sends|core.session_controls|core.coordinator|core.toolloop"
```

Expected: every test passes; the window test prints the number of requests per case. No real model, no network.

By hand with a stand-in or local model: Create > Run controls, start a song in Compose with AI, press Pause, wait for "Paused", press Resume,
press Cancel run. The Session tab lists what was answered and doesn't offer Resume interrupted run.

Plants (both must turn the window test red): the bar without the service (today's wiring), and `storedRunStatus` always ok.
