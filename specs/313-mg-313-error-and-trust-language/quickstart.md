# Quickstart: MG-313 validation

1. `python -I scripts/ux_trust_check.py check` → `trust language: ... 0 defects`.
2. `python -I tests/scripts/test_ux_trust_check.py` → all seeded claims refused.
3. `python -I scripts/ux_glossary_check.py` → still 0 defects (copy uses glossary labels).
4. `ctest --preset windows-msvc-release -R "^ux\.trust"` and core-only.
