# Contract: studio analyze --all seams block and --engine-mode

## studio analyze
- `studio analyze --all [address] [--seeds LIST] [--engine-mode default|boundary-aware] --json`
- Output (`mg.studio.analyze/1`) gains an optional key `seams` (object, `mg.seam_report/2`). It is present if and only
  if `--all` is given. Every other key is unchanged.
- Equality: for a MIDI file F, `studio analyze --all --input F` `.seams` equals `midigenesis analyze F --all` `.seams`
  after one shared serialisation.

## studio snapshot
- `studio snapshot --input PLAN.mgl --out FILE [--engine-mode default|boundary-aware]`: FILE is the realisation of
  PLAN in that mode. In default mode the file is byte-identical to the file before this feature. For an SMF output,
  `output.overlap_rewrites` counts the same-pitch overlaps the SMF writer shortened (the file differs from the realised
  notes there; research 603b92af9).

## Realisation assertions (FR-009)
- `--humanize off` and `--groove 0` are accepted with an MGL input; the output gains `realisation`
  {source "mgl_plan", seed, engine_mode, humanize "off", groove 0, notes_sha256 (scored-notes rule on the realised
  score; equals analyze's `seams.scored_notes.notes_sha256` for the same plan, seed and mode)}.
- `--humanize` other than off, or with a non-MGL input: `studio.usage.humanize`, exit 2. `--groove` other than 0, or
  with a non-MGL input: `studio.usage.groove`, exit 2.

## Errors
- `--engine-mode` with a value other than `default|boundary-aware`: `studio.usage.engine_mode`, exit 2, message lists
  `default|boundary-aware`.
- `--engine-mode` with a non-MGL input: `studio.usage.engine_mode`, exit 2.

## Seam guard
- `_cli_allow` gains `src/cli/studio_analyze_seams.cpp|seam_metrics\.h|1|...` and
  `src/cli/studio_analyze_seams.cpp|seamReport|2|...` (reason: MG-891, analysis only). No other CLI file gains a seam
  pattern. A planted extra `seamReport` use in that file is refused (self-test).
