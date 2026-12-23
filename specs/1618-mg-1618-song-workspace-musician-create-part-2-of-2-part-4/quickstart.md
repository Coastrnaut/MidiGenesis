# Quickstart: MG-1618

1. Build Release (slot). `ctest --preset agent-ninja-release -R "^backlog\.cap_0220\.ac04_musicxml_import_round_trip$"` passes.
2. Area: `ctest --preset agent-ninja-release -R "musicxml"` passes (foreign, bad_files, limits, lint, losses unchanged).
