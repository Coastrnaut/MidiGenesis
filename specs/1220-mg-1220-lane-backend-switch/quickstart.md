# Quickstart: MG-1220

```text
ctest --preset agent-ninja-release -R "^evidence\.r8_lane_switch$"
```

Expected: `lane-switch tests: OK`. The test copies tests/evidence/cli_backend/fixtures/lane/ into its work folder,
runs the planted pass case and the eight refusals, and the five guard cases (all `mock: true`).
