# Contract: MG-4188 remarks

- post.json: `"remarks": [ ...MG-4253 objects..., {"code", "lines", "count", "unit", "message"} ]`, present only when
  not empty (as today). No new reason; `state` unchanged.
- Rebuild and `scores` step event data: `"remarks": [ ...MG-4253 strings..., "<code>: <count> <unit> on line(s) <lines>" ]`.
- `factory post`: `note <code>: <message>` lines on standard output (MG-4253's filled-row lines stay `remark ...`);
  `factory rebuild`: `note <code>: <message>` on standard error (lead's decision 4 of 23 December, after research's MG-4221
  ruling: a new remark on existing charts is a note, never a warning); exit codes unchanged.
- `factory status --run`: `marks with no effect: <song>  <title>  <code>: <message>` per song and code and
  `marks with no effect in this run: <code>: <count> <unit> in <n> song(s)` per code; `--json` gains
  `ignored_marks` {songs: [{song, title, remark}], totals: [string]} only when a song has one.
- Delivery index note: `; marks with no effect: <code> <count> <unit>, ...` only when the song has one.
- Run song list (studio panel): per song the newest entries; the check column counts the kinds.
- A song without entries: post.json and events.jsonl byte-identical to the base revision (fixed times).
