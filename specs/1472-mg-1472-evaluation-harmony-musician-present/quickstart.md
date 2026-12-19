# Quickstart: MG-1472

1. Reconfigure and build `agent-ninja-release` through the build token.
2. `ctest --preset agent-ninja-release -R "^backlog\.cap_01(47|49)\."` → each prints `harmony_overlay_check: OK`.
