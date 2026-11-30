# Quickstart: MG-312 validation

1. `python -I scripts/design_tokens.py check` → `design tokens: 3 themes, ... 0 defects`.
2. `python -I tests/scripts/test_design_tokens.py` → all seeded defects detected.
3. Read docs/round3/design/design-system.md: generated contrast table lists every pair with its ratio.
4. `ctest --preset windows-msvc-release -R "^design\."` and core-only.
