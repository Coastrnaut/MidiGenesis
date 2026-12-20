# Contract: `studio song create --lane offline [--out-dir DIR]`

## Options

- `--lane offline`: another value exits 2 with `studio.usage.lane`; with `--provider` other than `offline` exits 2 with `studio.usage.lane`. Both before anything is saved.
- `--out-dir DIR`: with `--out` or `--plan-out`, or with `--until` brief, plan or review, exits 2 with `studio.usage.out_dir` before anything is saved. Otherwise writes `DIR/song.mid` and `DIR/song.mgl` at generate (result `output` and `plan_output` as before).

## Result

As before, plus `lane` (see data-model.md) when `--lane offline` is given. Without `--lane` and `--out-dir` the result is unchanged.
