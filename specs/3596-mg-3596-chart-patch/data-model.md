# Data model: MG-3596

## ChartPatch (`mg.chart.patch/1` request)

| Field | Meaning |
|---|---|
| `branch` | branch name or id (default main) |
| `base_revision` | `rev_...` the patch was made on |
| `source_sha256` | SHA-256 of the kept source text |
| `block` | `{kind: PAT|SECTION, name}` |
| `old_block_sha256` | SHA-256 of the block's exact bytes |
| `new_block` | the replacement block text |
| `scope.lanes` | stable lane (track) ids, at least one |
| `scope.begin`, `scope.end` | half-open ticks, begin < end |
| `scope.placement`, `scope.iteration` | optional, together: `s<i>.l<j>.p<k>` and a pass from 0 |
| `fields` | subset of pitch, start, length, velocity, articulation, notes, controls; at least one |

## PatchResult (`mg.chart.patch/1` result)

- `schema`, `verdict` (`staged` or `refused`);
- `refusals` `[{code, message}]`;
- `candidate` (id, or null);
- `block` `{kind, name, line, old_sha256, new_sha256}`;
- `scope` `{lanes, begin, end}`: the ticks actually used, which are the pass ticks when a placement is given;
- `check` `{base: {errors, warnings}, result: {errors, warnings}, new_errors: [F1 findings]}`;
- `changes` `{notes_added, notes_removed, notes_changed, controls_changed}`;
- `preview` `{old_block, new_block}`.

## RepairRecord (`mg.chart.repair/1`)

- `schema`, `outcome`: one of `repaired`, `attempts_used`, `no_progress`, `cancelled`, `uncertain`, `failed`,
  `nothing_to_repair`;
- `attempts` `[{n, request_sha256, reply_sha256, status (ok|uncertain|failed|cancelled), block, verdict, refusals,
  errors_before, errors_after, fixed}]`;
- `candidate`: the last valid candidate id, or null;
- `errors` `{start, end}`.

State: the loop starts only when there are errors, then runs one attempt and possibly a second. Each attempt ends in one
of: staged with progress, staged without progress, refused, uncertain, failed or cancelled. There are at most 2
attempts. A repair candidate may replace up to two blocks of the head, one per attempt.
