# Contract: core.mgl_guide_examples_lint (MG-3792)

Command: `mg_core_tests mgl_guide_examples_lint_check <repo root>`

- Reads `README.md`, `docs/**/*.md` without `docs/lab`, and `examples/morning_canon.mgl`; complete examples = fenced `mgl` or
  `text` blocks starting with `MGL 1` (and the example song). Also examines the 8 examples of the lint-clean model reference.
- For each example prints `<doc>#<n>: findings=0 skipped=0`; on a finding prints it and fails.
- Requires at least 10 guide examples, at least 1 of them in docs/mgl/grammar.md.
- Frozen reference: prints `frozen model reference: findings=10 known=10`; any difference from the list fails.
- Planted collision: prints `planted: lint.band.sustained_overlap <track>/PLANTED_PAD in <doc>#<n>`.
- Success line: `mgl_guide_examples_lint_check: OK guides=N reference=8`.
