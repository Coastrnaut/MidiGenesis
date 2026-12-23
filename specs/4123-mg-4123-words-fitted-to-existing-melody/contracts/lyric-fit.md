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

Syllables whose tick no longer starts a note are left out and named in the export report (FR-008):
- `midi_lyric_left_out: track <N> '<part>': <K> fitted syllables left out, no note starts at their place any more:
  <text> (bar <B>), ...` on one line per part (one syllable: `1 fitted syllable left out, no note starts at its place any
  more: ...`); at most 50 named, then ` and <M> more`;
- `export_drop: lyric_left_out=<K>` after it; both count in `export_report: <file> items=<N>`;
- in `export_report.json` one item per syllable: kind `lyric_left_out`, disposition `dropped`, class `cosmetic`;
- in the notes of a production folder the line without its first word.

## A compile over fitted words (FR-007)
`<words>` is `<part>: "<words as typed>"`, several joined by `; ` (cut at about 60 bytes with `...`; at most four, then
`<K> more parts`).
- Before (code `mgl.panel.confirm_replace` in the plan editor; `ws.plan.replace`, exit 7, in `plan apply` without
  `--replace`): `Compiling drops the words fitted to the melody (<words>). The current version stays in the history with
  these words (Undo returns to it). Press Apply again to compile.` With hand edits or other music as well: `Compiling
  replaces ..., and drops the words fitted to the melody (<words>). ...`
- After (Load MGL plan; Apply in a document without a workspace; `warnings` of `plan apply --replace`): `The words fitted
  to the melody were dropped (<words>); the version before this one keeps them.`
- Without fitted words every text and outcome is the one of MG-464 and MG-686.
