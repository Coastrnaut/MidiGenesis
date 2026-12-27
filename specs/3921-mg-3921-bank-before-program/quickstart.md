# Quickstart: MG-3921

1. Build mg_core_tests through the build token.
2. `ctest --preset agent-ninja-release -R "^backlog\.cap_0502\.ac03_"` through the test token: passes.
3. Touched area: `-R "smf|midi_|bank|program|cap_0500b|cap_0173|export"`.
