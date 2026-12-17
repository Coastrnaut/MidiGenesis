# CLI contract

```text
midigenesis preview ID [existing options]
    [--key TONIC:SCALE [--chords PLAN]]
    [--fit-parent CHART --dialect funk|industrial --section N [--lane CODE]]
    [--fit-report FILE.json]
midigenesis generate [existing options] [--key TONIC:SCALE]
    [--chords PLAN | --fit-parent CHART --dialect D --section N [--lane CODE]] [--fit-report FILE.json]
```

- PLAN: comma-separated roman numerals (in the key) or chord symbols, one per bar, cycled.
- Fitted stdout line (after the existing `preview ...` line; for generate one per fitted track, after the existing lines):
  `fit track=<name> key=<tonic>:<scale> chords=<sym,sym,...> source=<given|diatonic|declared|estimated> strong=<n> moved=<m>`
  (percussion: `fit track=<name> percussion, not fitted`).
- Refusals, exit 5, message prefixed `[cli.fit]`, nothing written: preview `--chords` without `--key`;
  `--fit-parent` with `--key`, `--chords` or `--start-bar`; `--fit-parent` without `--dialect`/`--section`; `--dialect`,
  `--section` or `--lane` without `--fit-parent`; `--fit-report` without a fit option; section out of range; unknown
  lane; `[fit.plan_empty]` / `[fit.plan_chord]` for a bad plan; generate `--chords` without a key (`--key`).
- Without the new options: unchanged bytes and stdout.
