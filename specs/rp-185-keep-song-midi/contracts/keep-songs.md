# Contract: docs/lab/keep_songs.py and per-script naming

## API
- `Songs(experiment, root=out/experiments)`: claims `<root>/<experiment>/<utc>[-n]/songs/`; attributes `dir`, `count`
  (kept MIDI files).
- `Songs.keep(path, arm, unit, seed, model="", command="", sources=()) -> Path | None`: copies an existing song and
  its existing sources, appends index rows; returns None for a missing song. Thread-safe.
- `set_aside(path)`: renames an existing file or folder to `<stem>.<utc><suffix>` (never overwriting); no-op when
  missing.

## Index
Header `file,kind,experiment,arm,unit,seed,model,sha256,command` (same as `SONG_INDEX` in
`scripts/experiments/run_experiment.py`).

## Per-script naming

| Script | experiment | arm | unit | seed | sources |
|---|---|---|---|---|---|
| cookbook/sweep.py | cookbook-sweep | preset | `<role>-<engine>` (`base` for the role probe) | seed | .mgproj |
| cookbook/listening_pairs.py | cookbook-listening-pairs | pairs | `pairNN_A`/`pairNN_B` | 1 | .mgproj |
| eng-support/tools/rp169_probe.py | rp169-probe | probe | step name | `--seed` or `na` | `--project` file |
| paper/exp/x3_run.py | paper-x3 | param | `<strategy>_<level>` | seed | none |
| paper/exp/posthoc_x3_levels.py | paper-x3-levels | param | `<strategy>_<value>` | seed | none |
| paper/exp/x8_run.py | paper-x8 | `<provider>-<arm>` / proxy arm | `<prompt>_a|b|rt` / prompt | seed | .mgl (plan or decompiled), .mgproj |
| paper/exp/x12_run.py | paper-x12 | prose / structured / mgl | brief id (`_rerun`) / `<fixture>_a|b` | seed | .mgl fixture, .mgproj |
| paper/exp/x567_run.py | paper-x567 | x5-roundtrip / x6-`<kind>` / x7-prose | piece / brief id | seed | .mgl, .mgproj |
| params/sweep.py | params-sweep | config tag / probes | song / probe tag | seed | .mgl, .mgproj |
| songs/build.py | lab-songs | H / E | song name | seed | .mgl, .mgproj |
| songs2/build.py | lab-songs2 | H / E | song name | seed | .mgl, .mgproj |
| ep-pilot/build.py | ep-pilot | ep | track name | seed | .mgl, .mgproj |
| mg621-sentence/sentence_lab.py | mg621-sentence-lab | engine tag / `<variant>_<mode>_u<unit>` | song | seed | .mgl, .mgproj |
| mg621-sentence/reference_recurrence.py | mg621-reference-recurrence | songs / songs2 | plan stem | seed | .mgl, .mgproj |
| p1/extract.py | p1-extract | branch | name | na | .mgproj |

Project-only songs (x6 perturbations, sentence_lab variants) are kept as the .mgproj with kind `source`.
