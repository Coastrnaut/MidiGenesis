# Contract: core.mgl_guide_examples_lint (MG-3792)

Command: `mg_core_tests mgl_guide_examples_lint_check <repo root>`

- Reads `docs/mgl/README.md`, `docs/mgl/grammar.md`, `tests/resources/generated/reference/mgl/model-reference.md`,
  `examples/morning_canon.mgl`; complete examples = fenced `mgl` blocks starting with `MGL 1` (and the example song).
- For each example prints `<doc>#<n>: findings=0 skipped=0`; on a finding prints the formatted finding and fails.
- Requires at least 10 examples.
- Planted collision: prints `planted: lint.band.sustained_overlap <a>/<b>`.
- Success line: `mgl_guide_examples_lint_check: OK examples=N`.
