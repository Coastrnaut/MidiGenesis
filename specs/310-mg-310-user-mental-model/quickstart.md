# Quickstart: MG-310 validation

1. `python -I scripts/ux_glossary_check.py` → `glossary: 17/17 terms, ... 0 defects`.
2. `python -I tests/scripts/test_ux_glossary_check.py` → all seeded defects detected.
3. `ctest --preset windows-msvc-release -R "^ux\.glossary"` and the core-only preset.
4. Read docs/round3/ux/glossary.md: each term has label, definition, not, avoid, related; six workflows.
