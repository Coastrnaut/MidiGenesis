# Research: RP-185

## R1 Layout and index
- Decision: copy engineering's layout and index header verbatim (`file,kind,experiment,arm,unit,seed,model,sha256,command`),
  `<run-utc>` as `YYYYMMDDTHHMMSSZ` (engineering strips `-` and `:` from the ISO stamp), `-2` suffix for a taken
  run folder, `_2` for a taken file name, names reduced to `[A-Za-z0-9._-]`, folder sources hashed as
  `<sha256>  <name>` lines like `sha256_path`.
- Rationale: one format for every song a person may want to import; tools reading engineering's index read ours.
- Alternatives: import engineering's `Context.keep_song` (rejected: it is a method of the runner's context bound to a
  frozen entry; research must not edit `scripts/`).

## R2 Copy instead of redirect
- Decision: scripts keep writing their working files where they did and the helper copies each song.
- Rationale: later scripts (x567, posthoc, x8_analyze, reference_recurrence) read the working paths; results stay
  reproducible byte for byte (FR-007).
- Alternatives: write songs straight into the keep folder (rejected: changes paths later scripts and reports read).

## R3 Concurrency
- Decision: one lock per `Songs`; run folder claimed with `mkdir` without `exist_ok` (atomic across processes).
- Rationale: cookbook sweep, params sweep, ep-pilot, sentence_lab and reference_recurrence keep from 4 threads.

## R4 Destructive steps
- Decision: `x8_run.py` and `rp169_probe.py` rename earlier logs / work folder to `<name>.<utc><ext>` via
  `set_aside`; `ep-pilot/build.py` drops the copy into the committed `midi/` folder.
- Rationale: owner rule "never delete"; committed files must not change.

## R5 Engineering `--experiment` option
- Finding: no research script calls `scripts/experiments/run_experiment.py` or `real_validation` (only prose in
  `docs/lab/round6/tools/blocks/*.py` mentions them), so no call needs the option.

## R6 Blind listening keys
- Decision: `listening_pairs.py` keeps songs as `pairNN_A/B` in the keep folder; the index `command` column names the
  engine, which is the answer key, but the keep folder is not the listening folder (OUT), so the blind rule holds.

## R7 Committed script hashes
- Finding: `docs/lab/paper/artifact-manifest.json` and `docs/lab/paper/exp/x8-results.json` record sha256 of
  x3/x12/x567/x8 scripts at the pinned run. No check compares them with current files (grep of tools/, tests/,
  cmake/). They stay untouched as historical records; the pinned bytes are in git history.
