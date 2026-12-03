# Data model: MG-632 Owner preference loop

## LoopVariant
- `id` (1..128 bytes, `[A-Za-z0-9._:@-]`, unique in a package; may be a candidate record hash)
- `clip` (source path as given; only its extension is used inside the listening folder)

## LoopDesign (input)
- `variants` (2..32), `pairs` (optional explicit unordered pairs; default all), `repeats` (default 2, <= pairs),
  `seed` (default 20261203). Trials = pairs + repeats <= 200.

## LoopTrial
- `trial` (1-based), `a` (variant on side A), `b` (variant on side B), `repeatOf` (0, or the trial it repeats with
  sides swapped).

## LoopPackage (answer key, `mg.listening.key/1`)
- `id` (`lp-` + 16 hex), `seed`, `variants`, `trials`, `sideA`/`sideB` counts per variant, `maxSideImbalance`,
  `minRepeatGap`. Serialized canonically; lives outside the listening folder.

## ListeningSheet (`sheet.csv`)
- `packageId`, `provenance` (`""` | `owner-run` | `synthetic-test`), `choices[trial]` in {none, A, B, same}.
- Validation: package id equals the key's; rows 1..N each once; choices A/B/=/same (case-insensitive) or blank;
  ratings present → provenance must be `owner-run` or `synthetic-test`.

## LoopResult (read-only output)
- `packageId`, `provenance`, `ownerListening` (bool), `synthetic` (bool), `trials`, `rated`,
  `repeats`, `repeatsRated`, `consistent`, `consistencyRate?`, `decisive`, `sideAChosen`, `sideARate?`,
  `fit` (MG-283 `PreferenceFit`: sufficiency, data label, comparisons), `ranking[]`:
  `position`, `id`, `compared`, `strength?`, `standardError?`, `comparisons`, `preferredOverAverage?`, `weight?`.

## ListeningImport (workspace write result)
- `task`, `recorded`, `skipped` (already active from this package and trial), `unrated`, `records[]` (event ids).
- Writes MG-504 `candidate.preference` events (`mg.candidate.preference/1`, unchanged schema) with reason
  `blind listening <package id> trial <n>`. No migration.

## State
Package: planned → written (sheet present). Sheet: blank → partially rated → rated (by the person, outside the
program). Import: per trial not imported → imported (active) → retired by an MG-504 reset (then importable again).
