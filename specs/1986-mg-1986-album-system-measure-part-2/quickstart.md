# Quickstart: MG-1986

Build `mg_core_tests` (agent-ninja-release) and run `ctest --preset agent-ninja-release -R "^album\.transition_detectors$"`.
Expected: `transition_detectors_check: OK` (three devices found on their planted songs, none on the controls, album
order kept, JSON byte-identical).
