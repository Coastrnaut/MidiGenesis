# Contract: `midigenesis chart check --identity`

```
midigenesis chart check --identity PARENT CANDIDATE --anchors ANCHORS.json [--dialect funk|industrial] [--json]
```

- PARENT and CANDIDATE: `.mid`/`.midi` (read as MIDI) or MG Chart text (compiled, then read as MIDI).
- Output: the report object of data-model.md with `--json`, else its `text`. Same inputs, same bytes. No file is written.

| Exit | Meaning |
|---|---|
| 0 | `pass` |
| 5 | `fail` (a blocking check failed) |
| 7 | `unknown`; also a holdout path refused by the corpus guard |
| 2 | usage (missing argument, bad `--dialect`, `--dialect` and anchors disagree, chart text without a dialect) |
| 3 | an input or the anchors file cannot be read |
| 4 | anchors not JSON or malformed (`chart.identity.anchors`), or a chart that does not compile or decode |
