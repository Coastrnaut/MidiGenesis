# Contract: E01 analysis result (MG-772)

- `analyze(ctx)` returns `outcome` in support | contrary | not_estimable (never null: check).
- support: `primary.estimate == 1.0` and `secondary.repeat_identity.rate == 1.0`; contrary: either below 1.0, every
  mismatch listed in `secondary.mismatches` with track and first differing event; not_estimable: `reason` and non-empty
  `coverage`.
- `primary`: `{metric, estimate, identical, n_units, mde: "not_applicable: ..."}`; no `p_raw`, no `interval`.
- `secondary.rt_c20_1`: `{upheld: bool, perturbations: [...], realisations: n, counterexamples: [...]}`.
- Files in ctx.out_dir: `hashes-release.tsv`, `hashes-core-release.tsv`, `hashes-fp-fast-probe.tsv` (when that arm
  ran), `mismatches.json`.
- Studio calls only: `--help`, `snapshot`, `metrics` (through ctx.studio).
