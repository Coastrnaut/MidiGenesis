# Quickstart: MG-3081

Build `mg_studio_tests` (Release, preset `agent-ninja-release`).

- `ctest -R "^gui\.zoom_frame_budget$" -V`: prints every run, then `zoom_frame_budget: OK`.
- `ctest -R "^(core\.pianoroll_.*|test_layered_roll_raster|backlog\.cap_0010\..*)$"`: same pictures and clicks.
