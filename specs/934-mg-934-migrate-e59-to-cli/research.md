# Research: E59 migration (MG-934)

Shared: MG-930 D1-D9, MG-931 E1-E2. E59 decisions (reversible lead decisions, 2026-12-07):

## H1. `analyze --all --input` argv kept; no `--composite`
- Decision: today's argv stays; the C++ composite reader is the old `composite_of` (result.composite.score, else a
  `composite` report metric). The MG-895 parity pin uses a real `analyze --all --composite --input` capture on a
  development SMF as a fixture. e59.md proposes to research that the registered run add `--composite` (a decision on
  the registered analysis, outside a migration).
- Rationale: O10 and byte identity; D2/D7 say the analysis never computes the composite.
- Alternatives: add `--composite` now (rejected: changes the evidence-build outcome from not_estimable to estimated).

## H2. Controls from `lab control`
- Decision: one `lab control` call per (reference, kind, seed) with kind map chord -> constant; the output path is the
  old `controls/<kind>-<song>-s<seed>.mid`; the calls come after all reference snapshots and before `metrics card`,
  in the old loop order (reference, kind, seed). A reference without an observed realisation makes no call and its
  controls are `no_reference_shape`.
- Rationale: the MG-919 G3 report shows byte identity with E59's writer on development inputs.

## H3. Listing fields
- Decision: controls.json `controls[]` = {unit, kind (old name), song, seed, shape {tempo_usec, metre, quarters}, sha256}
  from the recorded control result; quarters printed in Python float form; `bars` dropped; `generator_seed_family`
  = BOOT_SEED; indent 1, sort_keys.

## H4. Bootstrap loop ported literally
- Decision: e59.cpp ports `separation`, `rank_auc` and the per-row loop: one RandomStream(BOOT_SEED) per row, ref drawn
  (by cluster then unit when clustered), then ctrl drawn, RESAMPLES times; interval by quantile7 at 0.025/0.975,
  rounded to 6 places as Python's round; share at or below 0.75.
- Rationale: identical draws and values.

## H5. Cluster bootstrap count for the runner
- Decision: the analysis returns the cluster counts it used (the old `stats.CLUSTER_BOOTSTRAPS` appends) in its envelope
  so the runner's MG-721 check sees the same list; the step list hands them to the runner's existing hook.

## H6. Keys read (condition 9)
- Decision: key list in contracts/entry-e59.md; real captures on development songs include a `lab control` result for
  each kind, an `analyze --all --input` result, an `analyze --all --composite --input` result and `metrics card --all`.

## H7. Seeds in the equivalence run and in the controls pin
- Decision: `equiv run` on S inputs overrides SONGS to the development ids and, if the comparator refuses the
  registered generator seeds (`registered_seed`), SEEDS to development seeds 9401..9403 on both sides; only
  `overrides` differs. The controls pin is a direct test (no statistic): `lab control` vs the oracle's
  write_smf(make_control(...)) for the three kinds x the registered SEEDS on the S shapes and the class I shapes.
- Rationale: the pin names SEEDS; the comparator's seed refusal guards statistics, which the pin never computes.
