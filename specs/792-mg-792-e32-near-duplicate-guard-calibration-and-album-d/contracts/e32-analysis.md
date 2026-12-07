# Contract: E32 analysis (MG-792)

`scripts/experiments/e32/analysis.py`, `analyze(ctx) -> dict`, called by `run_experiment.py E32`.

## Studio calls (all `midigenesis_ws studio ... --json`, configuration `release`)
1. `--help` once: the catalog; `ROUTE` items missing -> return `{"outcome": "not_run", "reason": "route_missing: ..."}`
   naming every missing item, no other call.
2. Per song and copy: `lab plant --song F --transform T --level 1 --seed S --out X.mgproj`.
3. Per album (one per song: the original plus its 10 copies; per negative pair: the two songs, with the bible file for
   reuse pairs): `album create --project D --file album.json`, `album add-track --project D --song X --id tN`,
   `album duplicates --project D`.
4. Part 2: `auto album --project D --album-brief B --provider offline --seed S --guard off|on` then `album duplicates`.

Any call with exit code outside 0..10 or a timeout: `ctx.exclude(unit, "timeout"|"crash exit N")`; a refusal (non-zero):
`ctx.exclude(unit, "refused exit N <code>")`.

## Result
`outcome` in support | null | contrary | not_estimable (not_run only for the route refusal); `primary.p_raw` the
one-sided raw p; `primary.thresholds` both fold thresholds; `secondary` as plan.md; never an adjusted p.

## Outcome rule
support: p_raw < 0.05 and mean per-song recall > 0.8 and false-flag Wilson upper <= 0.1. contrary: some type with
recall 0 over its test copies, or false-flag point estimate > 0.1. not_estimable: fewer than 2 songs with a recall, or
a fold threshold cannot be chosen. null: otherwise.
