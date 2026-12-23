# Contract: MG-4188 remarks

- post.json: `"remarks": [ ...MG-4253 objects..., {"code", "lines", "count", "unit", "message"} ]`, present only when
  not empty (as today). No new reason; `state` unchanged.
- Rebuild event data: `"remarks": [ ...MG-4253 strings..., "<code>: <count> <unit> on line(s) <lines>" ]`.
- Factory CLI (post and rebuild): each entry printed on standard error as `warning <message>`, after MG-4253's lines;
  standard output and exit codes unchanged.
- Run song list: per song the newest entries; per run one line per code `<code>: <count> <unit> in <n> song(s)`.
- A song without entries: post.json and events.jsonl byte-identical to the base revision (fixed times).
