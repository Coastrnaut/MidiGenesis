# Quickstart: MG-311 validation

1. `python -I scripts/ux_wireframes.py check` → `wireframes: 14 SVGs, ... 0 defects`.
2. `python -I tests/scripts/test_ux_wireframes.py` → all seeded defects detected.
3. Open any docs/round3/ux/wireframes/*.svg in a browser: label "Conceptual wireframe — not built UI" is visible.
4. `ctest --preset windows-msvc-release -R "^ux\.wireframes"` and core-only.
