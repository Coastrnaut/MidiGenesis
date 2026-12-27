# Quickstart: MG-3335

1. Build Release with the agent preset.
2. Run `ctest --preset agent-ninja-release -R "^(backlog\.mg3335\.|cli\.r7_smf$)"`.

The fixture pairs are written by the test into its own work folder, one per source ask (see the spec's AC table).
