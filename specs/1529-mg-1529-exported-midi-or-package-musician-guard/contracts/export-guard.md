# Contract: safe export

```text
midigenesis export SONG --dir DIR --exclude-muted
score_notation: bar 3, part 1 "Lead": 2 notes written as F instead of E#
```

`bundle.all_muted`: every track with music is muted; nothing was written. `export.target_changed`: a planned file is not as it was in the list; nothing was written.
At most 20 notation lines are printed; `midigenesis score-check --json` lists all. `score_notation: the score could not be read back, ...` means that nothing was checked.
