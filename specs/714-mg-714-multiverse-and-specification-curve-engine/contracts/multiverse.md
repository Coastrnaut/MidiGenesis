# Contract: multiverse command and functions

`python -I scripts/experiments/stats.py multiverse <results_dir> --declaration FILE [--out SUBDIR] [--json]`

- Reads `<results_dir>/result.json` (if present), the declaration and `<results_dir>/<raw>`.
- Writes exactly `multiverse-<primary>.json` and `multiverse-<primary>.svg` into `<results_dir>` or `<results_dir>/<SUBDIR>`.
- Exit 0 written; exit 2 usage or refusal (unknown dimension or option, missing or duplicate preregistered option,
  missing raw file, raw sha256 mismatch, frozen estimate conflict, output outside the results folder); nothing is
  written on exit 2. Message on stderr: `error: <reason>`.
- Functions: `validate_declaration(decl, rows) -> list[str]`, `enumerate_specifications(dims) -> list`,
  `sample_specifications(specs, dims, prereg, limit=512, seed=20261203)`, `analyse_specification(rows, options, decl)`,
  `specification_curve(decl, rows, frozen_estimate) -> dict`, `curve_svg(curve) -> str`, `robustness_label(share)`.
