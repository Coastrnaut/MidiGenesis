# Contract: diversity search reference screen (MG-1245)

Engine: `evo::diversitySearchCompositions(seed, cfg, fitness, opt)`; with `opt.references` non-empty the result's
report carries `reference_screen` (data-model.md); a reference refused by the screen returns its error code
(`screen.provenance`, `screen.label`, `screen.sources`) before any evaluation.

CLI: `studio lab qd --song S [--references MANIFEST] [--reference-policy flag|exclude]`.
- `--references`: the MG-669 manifest (`midigenesis.screen_references/1`); sources only.
- `--reference-policy` other than flag|exclude: refused by the command schema (`studio.usage.params`, naming `params/reference_policy`); given without `--references`: `studio.usage.reference_policy`
  (exit 2).
- Manifest errors map as in `studio screen` (parse 3 / usage 2 / io 4); a refused provenance exits 5.
- Without `--references` the output is unchanged.
