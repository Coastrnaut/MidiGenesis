# Contract: fitting words to a part (MG-4123)

## Command
`midigenesis studio lyric fit --project DIR --track ID --lyrics TEXT [--base-revision ID | --dry-run] [--json]`

- Writes one version on the branch (needs `--base-revision`, the head the person reviewed, unless `--dry-run`).
- Changes only `metadata["lyric.track.<ID>"]`; every note, chord, section, track setting and other entry stays.
- Exit 0 on success; 5 with `studio.validation.lyric` for an unknown track, a track without notes, words that do not
  parse (the parser's message) or more than 4,096 note starts; `studio.usage.base_revision` as other writing commands.
- Text output, one line each:
  - `lyric fit: track <ID> '<name>': <set> syllables set, <left> left out`
  - per set syllable: `  <text> bar <B> notes <K>` with ` (stressed)` for a stressed one
  - `stress: <n> of <m> stressed syllables on strong beats` or `stress: no stress marks were given`
  - `left out: <t1>, <t2>, ...` when any is left out
- JSON `result`: `{"track", "name", "set", "left_out", "left_out_text":[...], "stressed", "stressed_on_strong",
  "share" (number, absent when none), "stress_marks", "groups":[{"text","stressed","bar","notes","tick"}],
  "revision" (absent on a dry run)}`.

## Window
Edit menu "Fit words to melody..." (object name `actionFitLyric`): part list (first lead part preselected), words box,
Fit (shows the same report lines, changes nothing), Save (enabled after a successful Fit; one version with the entry).
A part without notes: "This part has no melody to fit." and Save stays disabled.

## Export
For each track with an entry: one meta event FF 05 `<text>` at each event's tick where the track has a note starting
there; nothing else changes. Without entries the file is byte-identical to before.
