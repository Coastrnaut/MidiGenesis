# Quickstart: reproduce

1. Build the evidence commit with the recorded preset into `<build>/release` (and the other configurations the record
   lists).
2. `python -I scripts/experiments/evidence.py reproduce --build-dir <build>`
3. Expect `"outcome": "reproduced"` and exit 0; a `differs` report names the first differing number.

Tests: `ctest --preset agent-ninja-release -R "^governance\.r6_reproduce_"` (four tests, planted roots).
