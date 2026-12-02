# Quickstart: MG-571 Release readiness gate

1. `python -I scripts/release_readiness.py verify` - expect 9 area lines and `release: HOLD (OD-4)`; exit 0.
2. `python -I tests/scripts/test_release_readiness.py` - every planted defect detected.
3. `ctest --preset windows-msvc-release -R "^governance\.release_readiness"` - 2/2.
4. Lead, after the last gate: `python -I scripts/release_readiness.py write`, commit, then `check` reports OK.
