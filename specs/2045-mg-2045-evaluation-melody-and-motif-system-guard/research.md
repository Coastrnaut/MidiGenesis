# Research: MG-2045

## Readers of the list (ruling: version any metric reader)
- Decision: none. Searched the catalogue families: `melody.motif_recurrence` (interval 4-grams of the melody line),
  `longform.theme_recurrence` (motif tags), `song.hook_*` (their own hook search), development family (top-voice cells),
  V4 `hook_development` terms (CHART code, reads the chart's lanes). None calls `score.motifs` or the new function.
- Consequence: no metric id is versioned; values stay byte-identical.

## Figure length and line
- Decision: 4 notes of each part's melody line (highest note per onset, duration > 0), the motif discovery minimum.
- Alternatives: 4..8 like discovery (longer shared figures are listed by their 4-note windows; kept simple and bounded).

## Match rule
- Decision: key = (offsets from the window start, durations, interval sequence); a part joins an entry with its first
  window of that key. Rhythm-only (same offsets and durations, other intervals) produces a different key.
- Test-only switch: `SharedMotifOptions::requirePitchMatch` (default true) drops intervals from the key; never set by
  the MCP tool or the CLI.

## Output placement
- Decision: MCP `score.motifs` adds `shared` (array) and `shared_truncated` (bool) beside `items`, `themes` and paging
  fields; CLI `studio melody motifs --json` adds `shared` (array, empty with `--track`); same JSON builder for both.
