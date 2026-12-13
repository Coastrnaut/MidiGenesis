# Quickstart: the album loop's palette, motif and order checks

1. Run an album brief with a palette and a motif: `midigenesis_ws studio auto album --project P --album-brief B.json --provider offline --json`.
2. `midigenesis_ws studio auto log --project P --json`: the `album_check` record lists `palette:<track>` and `motif:<name>` items and a number in
   `sequence_percentile`.

Test: `core.r6_auto_album_loop` (extended; written, not run in this build phase).
