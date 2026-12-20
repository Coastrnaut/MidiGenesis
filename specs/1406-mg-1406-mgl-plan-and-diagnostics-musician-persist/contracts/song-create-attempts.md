# Contract: `studio song create --attempts N`

- `--attempts N`: N in 1..8; another value exits 2 `studio.usage.attempts`; N > 1 with `--until brief|plan|review` exits 2 `studio.usage.attempts`. Both before anything is saved.
- N = 1 or absent: unchanged.
- N > 1: result `attempts` (data-model.md); the draft head is the kept attempt; `--out`, `--plan-out`, `--out-dir` write the kept attempt.
- All attempts failed: exit code of a refused plan (`studio.song.attempts_failed`), error result `{draft, attempts}`, nothing committed.
- Later calls of the same flow report `attempts` from the flow record.
