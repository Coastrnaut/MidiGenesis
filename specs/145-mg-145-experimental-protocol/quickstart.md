# Quickstart: MG-145
1. `python -I scripts/protocol_check.py check` → `protocol clean (...)`.
2. `python -I tests/scripts/test_protocol_check.py` → all seeded defects detected.
3. `ctest --preset windows-msvc-debug -R governance.protocol` → both tests pass.
