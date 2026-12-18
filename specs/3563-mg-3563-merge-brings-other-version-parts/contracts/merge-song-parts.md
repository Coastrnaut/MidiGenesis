# Contract: song-wide parts in a merge

Applies to every merge (`ws::mergeEnvelopes`, so `stageMerge`, promotion, selective acceptance, the studio window, `studio branch merge`, `midigenesis_ws merge`, MCP `song.merge` and `song.promote`).

## Staged merge

`StagedMerge::leftOut`: a list of `{part, reason}` sorted by part (see data-model.md for the values). `applied` may contain `tempo`, `key` and `motif:<name>`.

## Report (`mergeActionReport`)

```json
"left_out": [{"part": "metre", "reason": "metre_not_merged"}, {"part": "region_lock:rl2", "reason": "lock_not_merged"}]
```

Always present (empty array when nothing is left out). The studio and MCP output schemas name it: an array of objects with the required strings `part` and `reason`.

## Plain text (`midigenesis_ws merge` without `--json`)

One line per part after the conflicts: `  left out <part>: <reason>`.

## Studio merge window

After Prepare, the status line ends with ` Left out: <part> (<reason>), ...` when the list is not empty.

## Unchanged

Items, conflicts, questions, exit codes, refusal codes and the stored song of a merge in which the other version changed none of these parts.
