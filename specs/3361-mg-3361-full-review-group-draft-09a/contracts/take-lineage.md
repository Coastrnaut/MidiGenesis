# Contract: takes in `studio song create` and `studio song status`

- `studio song create --brief B --resume --regenerate [--seed N] [--out F] [--json]`: needs a flow at generate or
  later; refuses `--attempts`, `--provider`, `--accept-plan-value` with `studio.usage.regenerate` (exit 2), nothing
  saved; contacts no provider (`calls` 0); output gains `take` (the new take) and `takes`.
- `studio song status --brief B [--lineage KIND] [--json]`: `takes` in order, filtered by KIND when given;
  `studio.usage.lineage` (exit 2) for another value; `takes_note` for an older flow.
- Text output: one line per take, "take N: LINEAGE seed S plan P12 midi M12" with "(replay of K)" or "(seed A to B)".
- MCP tool `studio.song.create` and `studio.song.status` gain the same parameters and keys.
