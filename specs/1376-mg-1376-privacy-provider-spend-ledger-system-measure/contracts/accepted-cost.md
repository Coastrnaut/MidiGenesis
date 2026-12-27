# Contract: `factory accepted-cost`

```text
midigenesis factory accepted-cost --run DIR [--picks] [--json]
```

- Reads DIR/run.json, DIR/cells/*/attempt-*/record.json and, with `--picks`, DIR/"0 Play first"/picks.json or
  DIR/picks.json. Writes nothing, sends nothing, takes no runner lock.
- Text output: one line per accepted song
  `<cell> attempts <n> retries <n-1> song <cost> accepted <cost> [at worst case] [at least]  <title>`, then
  `run accepted <a> of <cells> attempts <n> total <t> discards <d> fallbacks <f> per accepted song <p|none> [at least] [mock]`.
- `--json`: one `mg.factory.accepted_cost/1` object (data-model.md).
- Exit 0 on a report (error lines included), 2 on a refusal (`{"error":{code,message}}` on stderr, as the other batch
  rows), usage errors as the other factory rows.
