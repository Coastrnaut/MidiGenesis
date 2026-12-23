# Contract: the `motifReference` part of `midigenesis analyze`

Present in `midigenesis analyze FILE` (not with `--all`):

```json
"motifReference": {
  "tracks": ["LEAD"],
  "reference": {"bar": 1, "inIntro": true},
  "introEndBar": 5,
  "theme": {"bar": 5, "isReference": false, "laterCells": 3, "meanDistance": 0.0, "exactRepeats": 3},
  "note": "Report only, not a metric: the registered development metrics still measure against the opening cell; making them skip an intro needs a research or owner ruling."
}
```

Unknown: `"reference": {"bar": null, "reason": "no full cell"}`; `"theme": {"bar": null, "reason": "no full cell after the intro", "laterCells": 0, "meanDistance": null, "exactRepeats": 0}`. `introEndBar` is null without a leading intro. No schema literal; every other part of the output unchanged.
